#include <optional>
#include <string>
#include <string_view>
#include <variant>

#include <nio/formats/json.hpp>

#include <gtest/gtest.h>

namespace
{

struct AvOk
{
    bool operator==(const AvOk&) const = default;
};

struct AvFound
{
    std::optional<std::string> virus_name;

    bool operator==(const AvFound&) const = default;
};

struct AvError
{
    std::optional<std::string> error_msg;

    bool operator==(const AvError&) const = default;
};

enum struct AvStatus
{
    Ok,
    Found,
    Error,
    TooMany, // deliberately outside the range of AvResult::oneof_value below, for the test
};

std::string_view to_string(AvStatus s)
{
    switch (s) {
        case AvStatus::Ok:
            return "OK";
        case AvStatus::Found:
            return "FOUND";
        case AvStatus::Error:
            return "ERROR";
        case AvStatus::TooMany:
            return "TOO_MANY";
    }
    return "";
}

struct AvResult
{
    std::variant<AvOk, AvFound, AvError> oneof_value;
    static constexpr std::string_view discriminator = "status";

    AvStatus type() const
    {
        return static_cast<AvStatus>(oneof_value.index());
    }

    bool operator==(const AvResult&) const = default;
};

}

namespace nio::core
{
template <>
struct enum_parser<AvStatus>
{
    static std::optional<AvStatus> parse(std::string_view s)
    {
        if (s == "OK")
            return AvStatus::Ok;
        if (s == "FOUND")
            return AvStatus::Found;
        if (s == "ERROR")
            return AvStatus::Error;
        if (s == "TOO_MANY")
            return AvStatus::TooMany;
        return std::nullopt;
    }
};
}

using namespace nio::formats::json;

TEST(Oneof, WriteFound)
{
    AvResult in { .oneof_value = AvFound { .virus_name = "eicar" } };
    std::string s = to_json_str(in);
    EXPECT_NE(s.find(R"("status":"FOUND")"), std::string::npos);
    EXPECT_NE(s.find(R"("virus_name":"eicar")"), std::string::npos);
}

TEST(Oneof, RoundtripOk)
{
    AvResult in { .oneof_value = AvOk {} };
    auto got = from_json_str<AvResult>(to_json_str(in));
    EXPECT_EQ(got, in);
}

TEST(Oneof, RoundtripFound)
{
    AvResult in { .oneof_value = AvFound { .virus_name = "eicar" } };
    auto got = from_json_str<AvResult>(to_json_str(in));
    EXPECT_EQ(got, in);
}

TEST(Oneof, ParseError)
{
    auto got = from_json_str<AvResult>(R"({"status":"ERROR"})");
    EXPECT_EQ(got, (AvResult { .oneof_value = AvError {} }));
}

TEST(Oneof, UnknownDiscriminatorThrows)
{
    EXPECT_THROW((void) from_json_str<AvResult>(R"({"status":"WAT"})"), nio::core::error);
}

TEST(Oneof, DiscriminatorOutOfVariantRangeThrowsInsteadOfUb)
{
    EXPECT_THROW((void) from_json_str<AvResult>(R"({"status":"TOO_MANY"})"), nio::core::error);
}

TEST(Oneof, NonStringDiscriminatorIsCollectedInsteadOfThrown)
{
    std::vector<parse_error_info> errors;
    std::optional<AvResult> result;

    EXPECT_NO_THROW(result = from_json_str<AvResult>(R"({"status": 1})", errors));

    EXPECT_EQ(result, std::nullopt);
    ASSERT_EQ(errors.size(), 1);
    EXPECT_EQ(errors[0].path, "status");
    EXPECT_TRUE(std::holds_alternative<unexpected_kind_t>(errors[0].e));
}
