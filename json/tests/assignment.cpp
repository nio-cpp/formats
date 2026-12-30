#include <limits>
#include <optional>
#include <type_traits>

#include <gtest/gtest.h>

#include "nio/formats/json.hpp"

using namespace nio::formats::json;

static_assert(!std::is_convertible_v<int, value>);
static_assert(!std::is_convertible_v<bool, value>);
static_assert(!std::is_convertible_v<double, value>);
static_assert(!std::is_convertible_v<const char*, value>);
static_assert(!std::is_convertible_v<std::string, value>);
static_assert(!std::is_convertible_v<cref, value>);

static_assert(!std::is_constructible_v<value, std::nullptr_t>);
static_assert(!std::is_assignable_v<value&, std::nullptr_t>);
static_assert(!std::is_constructible_v<value_init, std::nullptr_t>);
static_assert(!std::is_assignable_v<ref, std::nullptr_t>);

// Known bug: comparing against these currently fails to compile (cmp_equal rejects them).
static_assert(json_scalar<char>);
static_assert(json_scalar<wchar_t>);
static_assert(json_scalar<char8_t>);
static_assert(json_scalar<char16_t>);
static_assert(json_scalar<char32_t>);
static_assert(json_scalar<signed char>);
static_assert(json_scalar<unsigned char>);

TEST(Equality, Values)
{
    value v(42);
    value v2(42);

    EXPECT_TRUE(v == v2);
}

TEST(Equality, Crefs)
{
    value v(42);
    value v2(42);

    EXPECT_TRUE(cref { v } == cref { v2 });
}

TEST(Equality, Refs)
{
    value v(42);
    value v2(42);

    EXPECT_TRUE(ref { v } == ref { v2 });
}

TEST(Equality, ValueRef)
{
    value v(42);
    value v2(42);

    EXPECT_TRUE(v == ref { v2 });
}

TEST(Equality, ValueCref)
{
    value v(42);
    value v2(42);

    EXPECT_TRUE(v == cref { v2 });
}

TEST(Equality, RefCref)
{
    value v(42);
    value v2(42);

    EXPECT_TRUE(ref { v } == cref { v2 });
}

TEST(Equality, ImplicitCrefToValueEmplaceBack)
{
    value json = value::object({ { "key", 7 } });
    std::vector<value> arr;

    arr.emplace_back(json["key"]);

    ASSERT_EQ(arr.size(), 1u);
    EXPECT_TRUE(arr[0] == 7);
}

TEST(Equality, IntegerValueEqualsRef)
{
    value other(1);

    EXPECT_TRUE(1 == ref { other });
    EXPECT_TRUE(ref { other } == 1);
}

TEST(Equality, ConstRefValueEqualsRef)
{
    value v(5);
    const value& cv = v;
    value v2(5);

    EXPECT_TRUE(cv == ref { v2 });
    EXPECT_TRUE(ref { v2 } == cv);
}

TEST(Equality, CrefEqualsScalar)
{
    value json = value::object({ { "x", 42 } });

    EXPECT_TRUE(json["x"] == 42);
    EXPECT_TRUE(42 == json["x"]);
}

// Scalar comparisons work for `ref` on either side: it converts to cref, and C++20 reverses
// operator== for a scalar on the left.
TEST(Equality, RefEqualsScalarBothSides)
{
    value json = value::object({ { "x", 42 } });
    ref r = json["x"];

    EXPECT_TRUE(r == 42);
    EXPECT_TRUE(42 == r);
}

TEST(Equality, ValueEqualsScalar)
{
    value v(42);

    EXPECT_TRUE(v == 42);
    EXPECT_TRUE(42 == v);
}

TEST(Equality, CrossKindNumericEquality)
{
    EXPECT_TRUE(value::integer(42) == 42u);
    EXPECT_TRUE(value::uinteger(42) == 42);
    EXPECT_TRUE(42u == value::integer(42));
    EXPECT_TRUE(42 == value::uinteger(42));

    EXPECT_FALSE(value::integer(-1) == 42u);
    EXPECT_FALSE(value::uinteger(std::numeric_limits<std::uint64_t>::max()) == -1);
}

TEST(Equality, RefEqualsBoolAndDoubleScalar)
{
    value json = value::object({ { "b", true }, { "f", 2.5 } });

    EXPECT_TRUE(json["b"] == true);
    EXPECT_TRUE(json["f"] == 2.5);
}

TEST(Equality, CrefEqualsStringLiteral)
{
    value json = value::object({ { "s", "hi" } });

    EXPECT_TRUE(json["s"] == "hi");
    EXPECT_TRUE("hi" == json["s"]);
    EXPECT_FALSE(json["s"] == "nope");
}

TEST(Equality, CrefEqualsStdStringAndStringView)
{
    value json = value::object({ { "s", "hi" } });
    std::string s = "hi";

    EXPECT_TRUE(json["s"] == s);
    EXPECT_TRUE(json["s"] == std::string_view("hi"));
}

TEST(Equality, CrefEqualsRuntimeCharPointer)
{
    value json = value::object({ { "s", "hi" } });
    std::string s = "hi";
    const char* p = s.c_str();

    EXPECT_TRUE(json["s"] == p);
    EXPECT_TRUE(p == json["s"]);
}

TEST(Equality, NullCharPointerNeverEqualsString)
{
    value json = value::object({ { "s", "hi" } });
    const char* p = nullptr;

    EXPECT_FALSE(json["s"] == p);
    EXPECT_FALSE(p == json["s"]);
}

TEST(Equality, ValueConstructedFromRuntimeCharPointerIsAString)
{
    std::string s = "hi";
    const char* p = s.c_str();

    value v(p);

    EXPECT_TRUE(v.is_string());
    EXPECT_EQ(v.as_string(), "hi");
}

TEST(Equality, ValueEqualsStringScalars)
{
    value v("hi");
    std::string s = "hi";

    EXPECT_TRUE(v == "hi");
    EXPECT_TRUE(v == s);
    EXPECT_TRUE(v == std::string_view("hi"));
    EXPECT_TRUE(v == s.c_str());
}

TEST(Equality, NullEqualsNullopt)
{
    value json = value::object({ { "n", std::nullopt }, { "s", "hi" } });
    value n = value::null();
    value not_n(0);

    EXPECT_TRUE(json["n"] == std::nullopt);
    EXPECT_TRUE(std::nullopt == json["n"]);
    EXPECT_FALSE(json["s"] == std::nullopt);

    EXPECT_TRUE(n == std::nullopt);
    EXPECT_TRUE(std::nullopt == n);
    EXPECT_FALSE(not_n == std::nullopt);
    EXPECT_FALSE(std::nullopt == not_n);

    EXPECT_TRUE(cref { n } == std::nullopt);
    EXPECT_TRUE(std::nullopt == cref { n });
}

TEST(Equality, NotEqualRewriteValueRef)
{
    value v1(1);
    value v2(2);

    EXPECT_TRUE(v1 != ref { v2 });
    EXPECT_TRUE(ref { v2 } != v1);
}

TEST(Equality, NotEqualRewriteCrefCref)
{
    value v1(1);
    value v2(2);

    EXPECT_TRUE(cref { v1 } != cref { v2 });
}

TEST(Assignment, RefAssignScalarsDirectly)
{
    value json = value::object({
        { "i", 0 },
        { "u", 0 },
        { "b", 0 },
        { "d", 0 },
        { "sv", 0 },
        { "lit", 0 },
        { "str", 0 },
        { "cptr", 0 },
        { "n", 0 },
    });

    ref { json["i"] } = std::int64_t(-7);
    ref { json["u"] } = std::uint64_t(7);
    ref { json["b"] } = true; //-V601
    ref { json["d"] } = 2.5;
    ref { json["sv"] } = std::string_view("view");
    ref { json["lit"] } = "literal";
    std::string s = "string";
    ref { json["str"] } = s;
    ref { json["cptr"] } = s.c_str();
    ref { json["n"] } = std::nullopt;

    EXPECT_EQ(json["i"].as_int64(), -7);
    EXPECT_EQ(json["u"].as_uint64(), 7u);
    EXPECT_EQ(json["b"].as_bool(), true);
    EXPECT_EQ(json["d"].as_floating(), 2.5);
    EXPECT_EQ(json["sv"].as_string(), "view");
    EXPECT_EQ(json["lit"].as_string(), "literal");
    EXPECT_EQ(json["str"].as_string(), "string");
    EXPECT_EQ(json["cptr"].as_string(), "string");
    EXPECT_TRUE(json["n"].is_null());
}

TEST(Assignment, RefAssignNullCharPointerBecomesNull)
{
    value json = value::object({ { "s", "hi" } });
    const char* p = nullptr;

    ref { json["s"] } = p;

    EXPECT_TRUE(json["s"].is_null());
}

TEST(Assignment, ObjectArrayLiteralsAcceptCrefAndRef)
{
    value other = value::object({ { "x", 7 } });

    value json = value::object({ { "k", other["x"] } });
    value arr = value::array({ other["x"], cref { other["x"] } });

    EXPECT_EQ(json["k"].as_int64(), 7);
    EXPECT_EQ(arr[0].as_int64(), 7);
    EXPECT_EQ(arr[1].as_int64(), 7);
}

TEST(Assignment, ValueAssignScalarsDirectly)
{
    value i(0);
    value u(0);
    value b(0);
    value d(0);
    value sv(0);
    value n(0);

    i = std::int64_t(-7);
    u = std::uint64_t(7);
    b = true; //-V601
    d = 2.5;
    sv = std::string_view("view");
    n = std::nullopt;

    EXPECT_EQ(i.as_int64(), -7);
    EXPECT_EQ(u.as_uint64(), 7u);
    EXPECT_EQ(b.as_bool(), true);
    EXPECT_EQ(d.as_floating(), 2.5);
    EXPECT_EQ(sv.as_string(), "view");
    EXPECT_TRUE(n.is_null());
}

TEST(Assignment, EmplaceBackAcceptsRawScalarsViaValueInit)
{
    value arr = value::array();

    arr.emplace_back(7);
    arr.emplace_back("text");
    arr.emplace_back(true); //-V601
    arr.emplace_back(value::floating(2.5));

    EXPECT_EQ(arr[0].as_int64(), 7);
    EXPECT_EQ(arr[1].as_string(), "text");
    EXPECT_EQ(arr[2].as_bool(), true);
    EXPECT_EQ(arr[3].as_floating(), 2.5);
}

TEST(Assignment, RefEmplaceBackAcceptsRawScalarsViaValueInit)
{
    value json = value::object({ { "arr", value::array() } });
    ref arr = json["arr"];

    arr.emplace_back(7);
    arr.emplace_back("text");

    EXPECT_EQ(arr[0].as_int64(), 7);
    EXPECT_EQ(arr[1].as_string(), "text");
}

TEST(Assignment, ObjectArrayLiteralsMixRawScalarsAndValues)
{
    value v = value::object({
        { "raw_int", 1 },
        { "raw_str", "two" },
        { "built", value::floating(3.5) },
        { "arr", value::array({ 1, "x", value::boolean(true) }) },
    });

    EXPECT_EQ(v["raw_int"].as_int64(), 1);
    EXPECT_EQ(v["raw_str"].as_string(), "two");
    EXPECT_EQ(v["built"].as_floating(), 3.5);
    EXPECT_EQ(v["arr"][0].as_int64(), 1);
    EXPECT_EQ(v["arr"][1].as_string(), "x");
    EXPECT_EQ(v["arr"][2].as_bool(), true);
}

TEST(Assignment, ObjectInitAcceptsEveryValueInitVariant)
{
    value src = value::object({ { "a", 123 } });
    const value& csrc = src;
    std::string s = "stdstring";
    std::string rt = "runtime";
    const char* p = rt.c_str();

    value v = value::object({
        { "value", value::string("built") },
        { "cref", csrc["a"] },
        { "ref", src["a"] },
        { "nullopt", std::nullopt },
        { "int64", std::int64_t(-5) },
        { "uint64", std::uint64_t(5) },
        { "bool", true }, //-V601
        { "string_view", std::string_view("view") },
        { "double", 2.5 },
        { "short", short(3) },
        { "unsigned", 9u },
        { "literal", "literal" },
        { "cptr", p },
        { "string", s },
    });

    EXPECT_EQ(v["value"].as_string(), "built");
    EXPECT_EQ(v["cref"].as_int64(), 123);
    EXPECT_EQ(v["ref"].as_int64(), 123);
    EXPECT_TRUE(v["nullopt"].is_null());
    EXPECT_EQ(v["int64"].as_int64(), -5);
    EXPECT_EQ(v["uint64"].as_uint64(), 5u);
    EXPECT_EQ(v["bool"].as_bool(), true);
    EXPECT_EQ(v["string_view"].as_string(), "view");
    EXPECT_EQ(v["double"].as_floating(), 2.5);
    EXPECT_EQ(v["short"].as_int64(), 3);
    EXPECT_EQ(v["unsigned"].as_uint64(), 9u);
    EXPECT_EQ(v["literal"].as_string(), "literal");
    EXPECT_EQ(v["cptr"].as_string(), "runtime");
    EXPECT_EQ(v["string"].as_string(), "stdstring");
}

TEST(Assignment, ArrayInitAcceptsEveryValueInitVariant)
{
    value src = value::object({ { "a", 123 } });
    const value& csrc = src;
    std::string s = "stdstring";
    std::string rt = "runtime";
    const char* p = rt.c_str();

    value arr = value::array({
        value::string("built"),
        csrc["a"],
        src["a"],
        std::nullopt,
        std::int64_t(-5),
        std::uint64_t(5),
        true, //-V601
        std::string_view("view"),
        2.5,
        short(3),
        9u,
        "literal",
        p,
        s,
    });

    ASSERT_EQ(arr.as_const_ref().array_size(), 14u);
    EXPECT_EQ(arr[0].as_string(), "built");
    EXPECT_EQ(arr[1].as_int64(), 123);
    EXPECT_EQ(arr[2].as_int64(), 123);
    EXPECT_TRUE(arr[3].is_null());
    EXPECT_EQ(arr[4].as_int64(), -5);
    EXPECT_EQ(arr[5].as_uint64(), 5u);
    EXPECT_EQ(arr[6].as_bool(), true);
    EXPECT_EQ(arr[7].as_string(), "view");
    EXPECT_EQ(arr[8].as_floating(), 2.5);
    EXPECT_EQ(arr[9].as_int64(), 3);
    EXPECT_EQ(arr[10].as_uint64(), 9u);
    EXPECT_EQ(arr[11].as_string(), "literal");
    EXPECT_EQ(arr[12].as_string(), "runtime");
    EXPECT_EQ(arr[13].as_string(), "stdstring");
}

TEST(Assignment, ValueCopyAssign)
{
    value v(1);
    value src("hello");

    v = src;

    EXPECT_TRUE(v == "hello");
    EXPECT_TRUE(src == "hello");
}

TEST(Assignment, ValueMoveAssign)
{
    value v(1);
    value src("hello");

    v = std::move(src);

    EXPECT_TRUE(v == "hello");
}

TEST(Assignment, ValueSelfCopyAssign)
{
    value v = value::object({ { "a", 1 } });
    const value& alias = v;

    v = alias; // self copy-assignment through a const alias, avoids -Wself-assign

    EXPECT_TRUE(v == value::object({ { "a", 1 } }));
}

TEST(Assignment, ValueAssignFromCref)
{
    value json = value::object({ { "key", 7 } });
    value v(0);

    v = json["key"]; // ref -> cref (implicit) -> value::operator=(cref)

    EXPECT_TRUE(v == 7);
}

TEST(Assignment, ValueAssignFromCrefChangesKind)
{
    value src("now a string");
    value v(42);

    v = cref { src };

    EXPECT_TRUE(v.is_string());
    EXPECT_EQ(v.as_string(), "now a string");
}

TEST(Assignment, RefAssignValueUpdatesUnderlyingDocument)
{
    value json = value::object({ { "x", 1 } });

    ref { json["x"] } = value::integer(99); // exercises operator=(value&&), not the scalar overloads

    EXPECT_EQ(json["x"].as_int64(), 99);
}

TEST(Assignment, RefAssignMoveValue)
{
    value json = value::object({ { "x", 1 } });
    value tmp("moved");

    ref { json["x"] } = std::move(tmp);

    EXPECT_EQ(json["x"].as_string(), "moved");
}

TEST(Assignment, RefStorePropagatesCrefIntoArray)
{
    value arr = value::array({ 1, 2, 3 });
    value other(100);

    // ref has no operator=(cref)/operator=(const ref&) on purpose, see RefCopyAssignRebindsInsteadOfWriting.
    arr[0].store(cref { other });

    EXPECT_EQ(arr.serialize(), "[100,2,3]");
}

// `ref` is a non-owning view, like a pointer: copy-assignment rebinds it, writing through is store() or operator=(value).
TEST(Assignment, RefCopyAssignRebindsInsteadOfWriting)
{
    value arr = value::array({ 1, 2, 3 });

    ref r0 = arr[0];
    r0 = arr[2]; // -V519

    EXPECT_EQ(arr.serialize(), "[1,2,3]");
    EXPECT_EQ(r0.as_int64(), 3);
    EXPECT_TRUE(r0 == ref { arr[2] });
}

TEST(Assignment, RefCopyAssignAcrossDocumentsRebinds)
{
    value doc1 = value::object({ { "a", 1 } });
    value doc2 = value::object({ { "a", 2 } });

    ref a = doc1["a"];
    a = doc2["a"]; // -V519

    EXPECT_EQ(doc1["a"].as_int64(), 1);
    EXPECT_EQ(a.as_int64(), 2);

    a = 999;
    EXPECT_EQ(doc1["a"].as_int64(), 1);
    EXPECT_EQ(doc2["a"].as_int64(), 999);
}

TEST(Assignment, ChainedRefAssignmentRebindsLeftmostRef)
{
    value json = value::object({ { "a", 1 }, { "b", 2 } });

    ref a = json["a"];
    ref b = json["b"];
    a = b = 7; // b = 7 writes through into json["b"]; a then rebinds to alias b

    EXPECT_EQ(a.as_int64(), 7);
    EXPECT_EQ(b.as_int64(), 7);
    EXPECT_EQ(json["a"].as_int64(), 1);
    EXPECT_EQ(json["b"].as_int64(), 7);
}

TEST(Assignment, RefStoreOwnConstViewIsANoop)
{
    value json = value::object({ { "x", 5 } });
    ref r = json["x"];

    r.store(r.as_const());

    EXPECT_EQ(r.as_int64(), 5);
}

TEST(Assignment, RefAssignChangesElementKindWithoutAffectingSiblings)
{
    value arr = value::array({ 1, 2, 3 });

    ref { arr[1] } = value::object({ { "k", 9 } });

    ASSERT_EQ(arr.as_const_ref().array_size(), 3u);
    EXPECT_TRUE(arr[0] == 1);
    EXPECT_TRUE(arr[1].is_object());
    EXPECT_EQ(arr[1]["k"].as_int64(), 9);
    EXPECT_TRUE(arr[2] == 3);
}

TEST(Assignment, SelfReferentialValueAssignFromOwnSubtree)
{
    value doc = value::object({ { "nested", value::object({ { "x", 5 } }) } });
    value expected = value(doc["nested"].as_const());

    doc = doc["nested"];

    EXPECT_TRUE(doc == expected);
}

TEST(json_array_access, out_of_bounds_throws)
{
    value v = value::from(std::vector<int> { 1, 2 });
    const cref arr = v.as_const_ref();

    EXPECT_EQ(arr[1].as_int64(), 2);
    EXPECT_THROW(arr[2], error);
    EXPECT_THROW(arr[3], error);
}
