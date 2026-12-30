#include "nio/core/meta/required_optional.hpp"

#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "nio/formats/json.hpp"

using namespace nio::formats::json;
using nio::core::required_optional;

namespace
{

struct Request
{
    required_optional<std::string> token;
    std::optional<std::string> session;
    std::string domain;

    bool operator==(const Request&) const = default;
};

struct Hello
{
    required_optional<std::string> name;
    bool operator==(const Hello&) const = default;
};

struct Bye
{
    bool operator==(const Bye&) const = default;
};

enum struct MessageType
{
    Hello,
    Bye,
};

std::string_view to_string(MessageType type)
{
    return type == MessageType::Hello ? "Hello" : "Bye";
}

struct Message
{
    std::variant<Hello, Bye> oneof_value;
    static constexpr std::string_view discriminator = "type";

    MessageType type() const
    {
        return static_cast<MessageType>(oneof_value.index());
    }

    bool operator==(const Message&) const = default;
};

struct Event
{
    required_optional<std::string> trace;
    std::variant<Hello, Bye> oneof_value;
    static constexpr std::string_view discriminator = "type";

    MessageType type() const
    {
        return static_cast<MessageType>(oneof_value.index());
    }

    bool operator==(const Event&) const = default;
};

// the order of the keys depends on the backend
::testing::AssertionResult SameJson(const std::string& got, const std::string& expected)
{
    auto got_value = value::parse(got);
    auto expected_value = value::parse(expected);
    if (got_value && expected_value && got_value->as_ref() == expected_value->as_ref()) {
        return ::testing::AssertionSuccess();
    }
    return ::testing::AssertionFailure() << got << " != " << expected;
}

} // namespace

template <>
struct nio::core::enum_parser<MessageType>
{
    static std::optional<MessageType> parse(std::string_view str)
    {
        if (str == "Hello")
            return MessageType::Hello;
        if (str == "Bye")
            return MessageType::Bye;
        return std::nullopt;
    }
};

TEST(RequiredOptional, WritesNullAndSkipsOptional)
{
    EXPECT_TRUE(SameJson(to_json_str(Request { .token = std::nullopt, .session = std::nullopt, .domain = "corp" }), R"({"token":null,"domain":"corp"})"));
}

TEST(RequiredOptional, WritesValue)
{
    EXPECT_TRUE(SameJson(
        to_json_str(Request { .token = std::string("t"), .session = std::string("s"), .domain = "corp" }),
        R"({"token":"t","session":"s","domain":"corp"})"));
}

TEST(RequiredOptional, ReadsNullAsEmpty)
{
    EXPECT_EQ(
        from_json_str<Request>(R"({"token":null,"domain":"corp"})"),
        (Request { .token = std::nullopt, .session = std::nullopt, .domain = "corp" }));
}

TEST(RequiredOptional, ReadsValue)
{
    EXPECT_EQ(
        from_json_str<Request>(R"({"token":"t","session":"s","domain":"corp"})"),
        (Request { .token = std::string("t"), .session = std::string("s"), .domain = "corp" }));
}

TEST(RequiredOptional, MissingKeyIsAnError)
{
    std::vector<parse_error_info> errors;
    EXPECT_EQ(from_json_str<Request>(R"({"domain":"corp"})", errors), std::nullopt);
    ASSERT_EQ(errors.size(), 1u);
    ASSERT_TRUE(std::holds_alternative<missing_field_t>(errors[0].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[0].e).field, "token");
}

TEST(RequiredOptional, NullOfAnotherFieldIsStillAnError)
{
    std::vector<parse_error_info> errors;
    EXPECT_EQ(from_json_str<Request>(R"({"token":null,"domain":null})", errors), std::nullopt);
    ASSERT_EQ(errors.size(), 1u);
    ASSERT_TRUE(std::holds_alternative<unexpected_kind_t>(errors[0].e));
    EXPECT_EQ(errors[0].path, "domain");
}

TEST(RequiredOptionalOneof, WritesNull)
{
    EXPECT_TRUE(SameJson(to_json_str(Message { .oneof_value = Hello { .name = std::nullopt } }), R"({"type":"Hello","name":null})"));
}

TEST(RequiredOptionalOneof, RoundtripOfAnAlternative)
{
    Message in { .oneof_value = Hello { .name = std::string("a") } };
    EXPECT_EQ(from_json_str<Message>(to_json_str(in)), in);
}

TEST(RequiredOptionalOneof, RoundtripOfNullInAnAlternative)
{
    Message in { .oneof_value = Hello { .name = std::nullopt } };
    EXPECT_EQ(from_json_str<Message>(to_json_str(in)), in);
}

TEST(RequiredOptionalOneof, MissingKeyOfAnAlternativeIsAnError)
{
    std::vector<parse_error_info> errors;
    EXPECT_EQ(from_json_str<Message>(R"({"type":"Hello"})", errors), std::nullopt);
    ASSERT_EQ(errors.size(), 1u);
    ASSERT_TRUE(std::holds_alternative<missing_field_t>(errors[0].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[0].e).field, "name");
}

TEST(RequiredOptionalOneof, WritesNullOfACommonField)
{
    EXPECT_TRUE(SameJson(
        to_json_str(Event { .trace = std::nullopt, .oneof_value = Bye {} }), R"({"type":"Bye","trace":null})"));
}

TEST(RequiredOptionalOneof, ReadsNullOfACommonField)
{
    EXPECT_EQ(
        from_json_str<Event>(R"({"type":"Bye","trace":null})"),
        (Event { .trace = std::nullopt, .oneof_value = Bye {} }));
}

TEST(RequiredOptionalOneof, MissingKeyOfACommonFieldIsAnError)
{
    std::vector<parse_error_info> errors;
    EXPECT_EQ(from_json_str<Event>(R"({"type":"Bye"})", errors), std::nullopt);
    ASSERT_EQ(errors.size(), 1u);
    ASSERT_TRUE(std::holds_alternative<missing_field_t>(errors[0].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[0].e).field, "trace");
}
