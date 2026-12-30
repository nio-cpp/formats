#include <array>
#include <unordered_set>

#include <gtest/gtest.h>

#include "nio/formats/json.hpp"

using namespace nio::formats::json;
using nio::core::ipv4;
using nio::core::ipv4_subnet;
using nio::core::ipv6;
using nio::formats::json::error;

TEST(BasicTypes, IntSerialization)
{
    int value_in = 42;
    value v(value_in);
    std::string expected_json = "42";
    EXPECT_EQ(v.serialize(), expected_json);
}

TEST(BasicTypes, IntDeserialization)
{
    value v = parse("42");
    int value_out = v.as<int>();
    EXPECT_EQ(value_out, 42);
}

TEST(BasicTypes, IntInvalidDeserialization)
{
    value v = parse(R"("not an int")");
    EXPECT_THROW(v.as<int>(), error);
}

TEST(BasicTypes, DoubleSerialization)
{
    double value_in = 3.14;
    value v(value_in);
    std::string expected = "3.14E0";

    EXPECT_EQ(v.serialize(), expected);
}

TEST(BasicTypes, DoubleDeserialization)
{
    value v = parse("3.14");
    double value_out = v.as<double>();
    EXPECT_DOUBLE_EQ(value_out, 3.14);
}

TEST(BasicTypes, DoubleInvalidDeserialization)
{
    value v = parse(R"("not a double")");
    EXPECT_THROW(v.as<double>(), error);
}

TEST(BasicTypes, BoolSerialization)
{
    bool value_in = true;
    value v(value_in); // -V601
    EXPECT_EQ(v.serialize(), "true");
}

TEST(BasicTypes, BoolDeserialization)
{
    value v = parse("false");
    bool value_out = v.as<bool>();
    EXPECT_EQ(value_out, false);
}

TEST(BasicTypes, BoolInvalidDeserialization)
{
    value v = parse(R"("not a bool")");
    EXPECT_THROW(v.as<bool>(), error);
}

TEST(BasicTypes, StringSerialization)
{
    std::string value_in = "hello";
    value v(value_in);
    EXPECT_EQ(v.serialize(), R"("hello")");
}

TEST(BasicTypes, StringDeserialization)
{
    value v = parse(R"("world")");
    std::string value_out = v.as<std::string>();
    EXPECT_EQ(value_out, "world");
}

TEST(BasicTypes, StringInvalidDeserialization)
{
    value v = parse("42");
    EXPECT_THROW(v.as<std::string>(), error);
}

TEST(BasicTypes, OptionalStringNull)
{
    value v = parse("null");
    std::optional<std::string> opt = v.as<std::optional<std::string>>();
    EXPECT_FALSE(opt.has_value());
}

TEST(BasicTypes, OptionalStringPresent)
{
    value v = parse(R"("test")");
    std::optional<std::string> opt = v.as<std::optional<std::string>>();
    ASSERT_TRUE(opt.has_value());
    EXPECT_EQ(*opt, "test");
}

TEST(Ranges, VectorSerialization)
{
    std::vector<int> vec = { 1, 2, 3 };
    value v = value::from(vec);
    EXPECT_EQ(v.serialize(), "[1,2,3]");
}

TEST(Ranges, VectorDeserialization)
{
    value v = parse("[4,5,6]");
    std::vector<int> vec = v.as<std::vector<int>>();
    EXPECT_EQ(vec, std::vector<int>({ 4, 5, 6 }));
}

TEST(Ranges, VectorWrongElementType)
{
    value v = parse(R"(["oops", 2])");
    EXPECT_THROW(v.as<std::vector<int>>(), error);
}

TEST(Ranges, EmptyVector)
{
    std::vector<std::string> vec = {};
    value v = value::from(vec);
    EXPECT_EQ(v.serialize(), "[]");

    auto parsed = parse("[]");
    auto parsed_vec = parsed.as<std::vector<std::string>>();
    EXPECT_TRUE(parsed_vec.empty());
}

TEST(Ranges, ArraySerialization)
{
    std::array<int, 3> arr = { 10, 20, 30 };
    value v = value::from(arr);
    EXPECT_EQ(v.serialize(), "[10,20,30]");
}

TEST(Sets, SetSerialization)
{
    value v = value::from(std::set<std::string> { "a", "b", "c" });
    EXPECT_EQ(v.serialize(), R"(["a","b","c"])");
}

TEST(Sets, SetDeserialization)
{
    const std::set<int> st = { 21, 76, 193 };
    value v = parse(R"([21,76,193])");
    EXPECT_TRUE(st == v.as<std::set<int>>());
}

TEST(Sets, SetInvalidValueType)
{
    value v = parse(R"(["a"])");
    EXPECT_THROW(v.as<std::set<int>>(), error);
}

TEST(Sets, SetDuplicationException)
{
    value v = parse(R"(["9","8","9"])");
    EXPECT_THROW(v.as<std::set<std::string>>(), error);
}

TEST(Sets, UnorderedSetSerialization)
{
    value v = value::from(std::unordered_set<std::string> { "q", "w" });
    const std::string s = v.serialize();
    EXPECT_TRUE(s == R"(["q","w"])" || s == R"(["w","q"])");
}

TEST(Sets, UnorderedSetDeserialization)
{
    const std::unordered_set<int> st = { 122, -77, 88 };
    value v = parse(R"([-77,88,122])");
    const auto parsed = v.as<std::unordered_set<int>>();
    EXPECT_EQ(st, parsed);
}

TEST(Sets, UnorderedSetInvalidValueType)
{
    value v = parse(R"([12])");
    EXPECT_THROW(v.as<std::unordered_set<std::string>>(), error);
}

TEST(Sets, UnorderedSetDuplicationException)
{
    value v = parse(R"(["D","B","B"])");
    EXPECT_THROW(v.as<std::unordered_set<std::string>>(), error);
}

TEST(Maps, MapSerialization)
{
    std::map<std::string, int> m = { { "a", 1 }, { "b", 2 } };
    value v = value::from(m);
    EXPECT_EQ(v.serialize(), R"({"a":1,"b":2})");
}

TEST(Maps, MapDeserialization)
{
    value v = parse(R"({"x":10,"y":20})");
    std::map<std::string, int> m = v.as<std::map<std::string, int>>();
    EXPECT_EQ(m.size(), 2);
    EXPECT_EQ(m["x"], 10);
    EXPECT_EQ(m["y"], 20);
}

TEST(Maps, MapInvalidValueType)
{
    value v = parse(R"({"a": "str instead of int"})");
    using Map = std::map<std::string, int>;
    EXPECT_THROW(v.as<Map>(), error);
}

TEST(Maps, UnorderedMapSerialization)
{
    std::unordered_map<std::string, bool> umap = { { "ok", true }, { "fail", false } };
    value v = value::from(umap);
    std::string serialized = v.debug_pretty_serialize();
    // Map order is undefined, so check contains
    std::string exp = R"({
  "fail" : false,
  "ok" : true
})";
}

TEST(Maps, UnorderedMapDeserialization)
{
    value v = parse(R"({"alpha":true,"beta":false})");
    std::unordered_map<std::string, bool> umap = v.as<std::unordered_map<std::string, bool>>();
    EXPECT_EQ(umap.size(), 2);
    EXPECT_TRUE(umap["alpha"]);
    EXPECT_FALSE(umap["beta"]);
}

TEST(IPv4, IPv4Serialization)
{
    ipv4 ip(192, 168, 1, 1);
    value v = value::from(ip);
    std::string serialized = v.debug_pretty_serialize();
    std::string exp = R"("192.168.1.1")";
    EXPECT_EQ(serialized, exp);
}

TEST(IPv4, IPv4Deserialization)
{
    value v = parse(R"("10.0.0.1")");
    ipv4 ip = v.as<ipv4>();
    EXPECT_EQ(ip, ipv4(10, 0, 0, 1));
}

TEST(IPv6, IPv6Serialization)
{
    ipv6 ip("2001:db8::1");
    value v = value::from(ip);
    std::string serialized = v.debug_pretty_serialize();
    std::string exp = R"("2001:db8::1")";
    EXPECT_EQ(serialized, exp);
}

TEST(IPv6, IPv6Deserialization)
{
    value v = parse(R"("::1")");
    ipv6 ip = v.as<ipv6>();
    EXPECT_EQ(ip, ipv6("::1"));
}

TEST(Subnets, IPv4SubnetSerialization)
{
    ipv4_subnet subnet = { ipv4(192, 168, 1, 0), ipv4(255, 255, 255, 0) };
    value v = value::from(subnet);
    std::string serialized = v.debug_pretty_serialize();
    std::string exp = R"("192.168.1.0/24")";
    EXPECT_EQ(serialized, exp);
}

TEST(Subnets, IPv4SubnetDeserialization)
{
    value v = parse(R"("10.0.0.0/16")");
    ipv4_subnet subnet = v.as<ipv4_subnet>();
    EXPECT_EQ(subnet.ip, ipv4(10, 0, 0, 0));
    EXPECT_EQ(subnet.mask, ipv4(255, 255, 0, 0));
}

TEST(LogLevel, LogLevelDeserialization)
{
    value v = parse(R"("debug")");
    nio::core::log::level lvl = v.as<nio::core::log::level>();
    EXPECT_EQ(lvl, nio::core::log::level::debug);
}

TEST(LogLevel, SecondsDeserialization)
{
    value v = parse(R"("1s")");
    std::chrono::nanoseconds ts = v.as<std::chrono::nanoseconds>();
    EXPECT_EQ(ts, std::chrono::seconds(1));
}

TEST(Maps, TupleSerialization)
{
    std::tuple<std::string, int> m = { "a", 1 };

    value v = value::from(m);
    EXPECT_EQ(v.serialize(), R"(["a",1])");
}

TEST(Maps, TupleDeserialization)
{
    std::tuple<std::string, int> exp = { "a", 1 };
    value v = parse(R"(["a",1])");

    std::tuple<std::string, int> t = v.as<std::tuple<std::string, int>>();

    EXPECT_EQ(t, exp);
}

namespace
{
std::optional<std::string> serialize_prefix(std::string_view json)
{
    std::optional<value> parsed = value::parse_prefix(json);
    if (!parsed)
        return std::nullopt;
    return parsed->serialize();
}
}

TEST(ParsePrefix, ArrayBeforeScript)
{
    EXPECT_EQ(serialize_prefix(R"([{"id":"as-1"},2]],false]);next();)"), R"([{"id":"as-1"},2])");
}

TEST(ParsePrefix, WholeInput)
{
    EXPECT_EQ(serialize_prefix(R"({"a":1})"), R"({"a":1})");
}

TEST(ParsePrefix, NumberAtTheEnd)
{
    EXPECT_EQ(serialize_prefix("42"), "42");
}

TEST(ParsePrefix, Incomplete)
{
    EXPECT_EQ(serialize_prefix("[1,"), std::nullopt);
}

TEST(BasicTypes, LimitsTheDepth)
{
    const auto parses = [](std::size_t depth, parse_options_t options) {
        const std::string json = std::string(depth, '[') + std::string(depth, ']');
        return std::pair { value::parse(json, options).has_value(), value::parse_prefix(json, options).has_value() };
    };

    const std::array results {
        parses(32, {}),
        parses(33, {}),
        parses(64, { .max_depth = 64 }),
        parses(65, { .max_depth = 64 }),
    };

    const std::pair yes { true, true };
    const std::pair no { false, false };
    EXPECT_EQ(results, (std::array { yes, no, yes, no }));
}
