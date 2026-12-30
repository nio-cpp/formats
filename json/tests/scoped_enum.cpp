#include <optional>
#include <string>
#include <string_view>

#include <nio/formats/json.hpp>

#include <gtest/gtest.h>

namespace
{

enum struct Status
{
    Ok,
    Found,
    Error,
};

std::string_view to_string(Status s)
{
    switch (s) {
        case Status::Ok:
            return "OK";
        case Status::Found:
            return "FOUND";
        case Status::Error:
            return "ERROR";
    }
    return "";
}

}

namespace nio::core
{
template <>
struct enum_parser<Status>
{
    static std::optional<Status> parse(std::string_view s)
    {
        if (s == "OK")
            return Status::Ok;
        if (s == "FOUND")
            return Status::Found;
        if (s == "ERROR")
            return Status::Error;
        return std::nullopt;
    }
};
}

using namespace nio::formats::json;

TEST(ScopedEnum, Write)
{
    EXPECT_EQ(to_json_str(Status::Found), R"("FOUND")");
}

TEST(ScopedEnum, Roundtrip)
{
    EXPECT_EQ(from_json_str<Status>(to_json_str(Status::Error)), Status::Error);
}

TEST(ScopedEnum, UnknownValueThrows)
{
    EXPECT_THROW((void) from_json_str<Status>(R"("WAT")"), nio::core::error);
}
