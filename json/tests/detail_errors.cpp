
#include <string_view>

#include <gtest/gtest.h>

#include "nio/formats/json.hpp"

using namespace nio::formats::json;
using nio::core::ipv4;
using nio::core::ipv4_subnet;
using nio::core::ipv6;

namespace
{

void expect_unexpected_kind_at_path(const parse_error_info& error, std::string_view path, kind_e expected, kind_e got)
{
    ASSERT_TRUE(std::holds_alternative<unexpected_kind_t>(error.e));
    const auto& unexpected_kind = std::get<unexpected_kind_t>(error.e);
    EXPECT_EQ(unexpected_kind.expected, expected);
    EXPECT_EQ(unexpected_kind.got, got);
    EXPECT_EQ(error.path, path);
    EXPECT_FALSE(error.type.empty());
}

void expect_unexpected_integer_kind_at_path(const parse_error_info& error, std::string_view path, kind_e expected)
{
    ASSERT_TRUE(std::holds_alternative<unexpected_kind_t>(error.e));
    const auto& unexpected_kind = std::get<unexpected_kind_t>(error.e);
    EXPECT_EQ(unexpected_kind.expected, expected);
    EXPECT_TRUE(unexpected_kind.got == kind_e::Int64 || unexpected_kind.got == kind_e::UInt64);
    EXPECT_EQ(error.path, path);
    EXPECT_FALSE(error.type.empty());
}

} // namespace

struct Address
{
    std::string street;
    int house_number {};
    std::optional<std::string> apartment;
};

struct Person
{
    std::string name;
    int age {};
    Address address;
};

struct Company
{
    std::string name;
    std::vector<Person> employees;
    std::optional<Address> headquarters;
};

struct Department
{
    std::string name;
    std::vector<Company> companies;
};

struct Organization
{
    std::string title;
    std::vector<Department> departments;
    std::optional<Person> ceo;
};

struct NetworkConfig
{
    ipv4 gateway;
    std::optional<ipv4> dns;
    ipv6 gateway6;
};

struct ServerInfo
{
    std::string name;
    ipv4 ip_address;
    NetworkConfig network;
};

struct DataCenter
{
    std::string location;
    ipv4_subnet subnet;
    std::vector<ServerInfo> servers;
};

struct Tag
{
    std::string name;

    auto operator<=>(const Tag& other) const = default;
};

struct Project
{
    std::string title;
    std::set<Tag> tags;
};

struct Metadata
{
    std::string value;
};

struct Configuration
{
    std::string name;
    std::map<std::string, Metadata> settings;
};

struct Service
{
    std::string service_name;
    std::unordered_map<std::string, int> ports;
};

TEST(ErrorCollection, MultipleMissingFieldsNestedLevels)
{
    std::string json_str = R"({
        "title": "TechCorp",
        "departments": [
            {
                "name": "Engineering",
                "companies": [
                    {
                        "name": "StartupA",
                        "employees": [
                            {
                                "name": "Alice",
                                "address": {
                                    "street": "Main St"
                                }
                            }
                        ]
                    }
                ]
            }
        ]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Organization>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 2);

    // age is checked before the nested address
    EXPECT_TRUE(std::holds_alternative<missing_field_t>(errors[0].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[0].e).field, "age");
    EXPECT_EQ(errors[0].path, "departments[0].companies[0].employees[0]");
    EXPECT_FALSE(errors[0].type.empty());

    EXPECT_TRUE(std::holds_alternative<missing_field_t>(errors[1].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[1].e).field, "house_number");
    EXPECT_EQ(errors[1].path, "departments[0].companies[0].employees[0].address");
    EXPECT_FALSE(errors[1].type.empty());
}

TEST(ErrorCollection, UnexpectedKindMultipleLevels)
{
    std::string json_str = R"({
        "title": "TechCorp",
        "departments": [
            {
                "name": "Engineering",
                "companies": [
                    {
                        "name": "StartupA",
                        "employees": [
                            {
                                "name": 12345,
                                "age": "thirty",
                                "address": {
                                    "street": "Main St",
                                    "house_number": "42"
                                }
                            }
                        ]
                    }
                ]
            }
        ]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Organization>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 3);

    expect_unexpected_integer_kind_at_path(errors[0], "departments[0].companies[0].employees[0].name", kind_e::String);
    expect_unexpected_kind_at_path(errors[1], "departments[0].companies[0].employees[0].age", kind_e::Int64, kind_e::String);
    expect_unexpected_kind_at_path(errors[2], "departments[0].companies[0].employees[0].address.house_number", kind_e::Int64, kind_e::String);
}

TEST(ErrorCollection, MultipleErrorsInArrayElements)
{
    std::string json_str = R"({
        "title": "TechCorp",
        "departments": [
            {
                "name": "Engineering",
                "companies": [
                    {
                        "name": "StartupA",
                        "employees": [
                            {
                                "name": "Alice",
                                "address": {
                                    "street": "Main St",
                                    "house_number": 10
                                }
                            },
                            {
                                "name": "Bob",
                                "age": 25,
                                "address": {
                                    "house_number": 20
                                }
                            },
                            {
                                "age": 30,
                                "address": {
                                    "street": "Oak Ave",
                                    "house_number": 30
                                }
                            }
                        ]
                    }
                ]
            }
        ]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Organization>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 3);

    EXPECT_TRUE(std::holds_alternative<missing_field_t>(errors[0].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[0].e).field, "age");
    EXPECT_EQ(errors[0].path, "departments[0].companies[0].employees[0]");
    EXPECT_FALSE(errors[0].type.empty());

    EXPECT_TRUE(std::holds_alternative<missing_field_t>(errors[1].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[1].e).field, "street");
    EXPECT_EQ(errors[1].path, "departments[0].companies[0].employees[1].address");
    EXPECT_FALSE(errors[1].type.empty());

    EXPECT_TRUE(std::holds_alternative<missing_field_t>(errors[2].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[2].e).field, "name");
    EXPECT_EQ(errors[2].path, "departments[0].companies[0].employees[2]");
    EXPECT_FALSE(errors[2].type.empty());
}

TEST(ErrorCollection, UnexpectedKindInOptionalFields)
{
    std::string json_str = R"({
        "title": "TechCorp",
        "departments": [
            {
                "name": "Engineering",
                "companies": [
                    {
                        "name": "StartupA",
                        "employees": [
                            {
                                "name": "Alice",
                                "age": 30,
                                "address": {
                                    "street": "Main St",
                                    "house_number": 10,
                                    "apartment": 123
                                }
                            }
                        ],
                        "headquarters": {
                            "street": 456,
                            "house_number": 20
                        }
                    }
                ]
            }
        ],
        "ceo": {
            "name": "John",
            "age": "fifty",
            "address": {
                "street": "CEO St",
                "house_number": 1
            }
        }
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Organization>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 3);

    expect_unexpected_integer_kind_at_path(errors[0], "departments[0].companies[0].employees[0].address.apartment", kind_e::String);
    expect_unexpected_integer_kind_at_path(errors[1], "departments[0].companies[0].headquarters.street", kind_e::String);
    expect_unexpected_kind_at_path(errors[2], "ceo.age", kind_e::Int64, kind_e::String);
}

TEST(ErrorCollection, UnexpectedKindForArrayAndObject)
{
    std::string json_str = R"({
        "title": "TechCorp",
        "departments": [
            {
                "name": "Engineering",
                "companies": "not an array"
            },
            {
                "name": "Sales",
                "companies": [
                    {
                        "name": "StartupB",
                        "employees": {
                            "name": "Alice"
                        }
                    }
                ]
            }
        ],
        "ceo": [1, 2, 3]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Organization>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 3);

    EXPECT_TRUE(std::holds_alternative<unexpected_kind_t>(errors[0].e));
    auto& err1 = std::get<unexpected_kind_t>(errors[0].e);
    EXPECT_EQ(err1.expected, kind_e::Array);
    EXPECT_EQ(err1.got, kind_e::String);
    EXPECT_EQ(errors[0].path, "departments[0].companies");
    EXPECT_FALSE(errors[0].type.empty());

    EXPECT_TRUE(std::holds_alternative<unexpected_kind_t>(errors[1].e));
    auto& err2 = std::get<unexpected_kind_t>(errors[1].e);
    EXPECT_EQ(err2.expected, kind_e::Array);
    EXPECT_EQ(err2.got, kind_e::Object);
    EXPECT_EQ(errors[1].path, "departments[1].companies[0].employees");
    EXPECT_FALSE(errors[1].type.empty());

    EXPECT_TRUE(std::holds_alternative<unexpected_kind_t>(errors[2].e));
    auto& err3 = std::get<unexpected_kind_t>(errors[2].e);
    EXPECT_EQ(err3.expected, kind_e::Object);
    EXPECT_EQ(err3.got, kind_e::Array);
    EXPECT_EQ(errors[2].path, "ceo");
    EXPECT_FALSE(errors[2].type.empty());
}

TEST(ErrorCollection, ValidationErrorIntOverflow)
{
    std::string json_str = R"({
        "title": "TechCorp",
        "departments": [
            {
                "name": "Engineering",
                "companies": [
                    {
                        "name": "StartupA",
                        "employees": [
                            {
                                "name": "Alice",
                                "age": 9223372036854775807,
                                "address": {
                                    "street": "Main St",
                                    "house_number": -18446744073709615
                                }
                            }
                        ]
                    }
                ]
            }
        ]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Organization>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 2);

    EXPECT_TRUE(std::holds_alternative<validation_error_t>(errors[0].e));
    EXPECT_EQ(errors[0].path, "departments[0].companies[0].employees[0].age");
    EXPECT_FALSE(errors[0].type.empty());

    EXPECT_TRUE(std::holds_alternative<validation_error_t>(errors[1].e));
    EXPECT_EQ(errors[1].path, "departments[0].companies[0].employees[0].address.house_number");
    EXPECT_FALSE(errors[1].type.empty());
}

TEST(ErrorCollection, ValidationErrorInvalidIpAddresses)
{
    std::string json_str = R"({
        "location": "US-East",
        "subnet": "192.168.1.0/33",
        "servers": [
            {
                "name": "web-server-1",
                "ip_address": "999.999.999.999",
                "network": {
                    "gateway": "192.168.1.1",
                    "gateway6": "not:valid:ipv6"
                }
            },
            {
                "name": "db-server-1",
                "ip_address": "192.168.1.10",
                "network": {
                    "gateway": "not.an.ip.address",
                    "dns": "8.8.8.256",
                    "gateway6": "2001:db8::1"
                }
            }
        ]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<DataCenter>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 5);

    EXPECT_TRUE(std::holds_alternative<validation_error_t>(errors[0].e));
    EXPECT_EQ(errors[0].path, "subnet");
    EXPECT_FALSE(errors[0].type.empty());

    EXPECT_TRUE(std::holds_alternative<validation_error_t>(errors[1].e));
    EXPECT_EQ(errors[1].path, "servers[0].ip_address");
    EXPECT_FALSE(errors[1].type.empty());

    EXPECT_TRUE(std::holds_alternative<validation_error_t>(errors[2].e));
    EXPECT_EQ(errors[2].path, "servers[0].network.gateway6");
    EXPECT_FALSE(errors[2].type.empty());

    EXPECT_TRUE(std::holds_alternative<validation_error_t>(errors[3].e));
    EXPECT_EQ(errors[3].path, "servers[1].network.gateway");
    EXPECT_FALSE(errors[3].type.empty());

    EXPECT_TRUE(std::holds_alternative<validation_error_t>(errors[4].e));
    EXPECT_EQ(errors[4].path, "servers[1].network.dns");
    EXPECT_FALSE(errors[4].type.empty());
}

TEST(ErrorCollection, UnexpectedKindForIpAddresses)
{
    std::string json_str = R"({
        "location": "US-East",
        "subnet": 12345,
        "servers": [
            {
                "name": "web-server-1",
                "ip_address": {"octets": [192, 168, 1, 1]},
                "network": {
                    "gateway": "192.168.1.1",
                    "dns": true,
                    "gateway6": 123
                }
            }
        ]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<DataCenter>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 4);

    expect_unexpected_integer_kind_at_path(errors[0], "subnet", kind_e::String);

    EXPECT_TRUE(std::holds_alternative<unexpected_kind_t>(errors[1].e));
    auto& err2 = std::get<unexpected_kind_t>(errors[1].e);
    EXPECT_EQ(err2.expected, kind_e::String);
    EXPECT_EQ(err2.got, kind_e::Object);
    EXPECT_EQ(errors[1].path, "servers[0].ip_address");
    EXPECT_FALSE(errors[1].type.empty());

    EXPECT_TRUE(std::holds_alternative<unexpected_kind_t>(errors[2].e));
    auto& err3 = std::get<unexpected_kind_t>(errors[2].e);
    EXPECT_EQ(err3.expected, kind_e::String);
    EXPECT_EQ(err3.got, kind_e::Boolean);
    EXPECT_EQ(errors[2].path, "servers[0].network.dns");
    EXPECT_FALSE(errors[2].type.empty());

    expect_unexpected_integer_kind_at_path(errors[3], "servers[0].network.gateway6", kind_e::String);
}

TEST(ErrorCollection, MixedErrorTypesDeepNesting)
{
    std::string json_str = R"({
        "title": "GlobalCorp",
        "departments": [
            {
                "name": "IT",
                "companies": [
                    {
                        "employees": [
                            {
                                "name": 123,
                                "age": 30,
                                "address": {
                                    "street": "Main St",
                                    "house_number": 9999999999999
                                }
                            }
                        ]
                    }
                ]
            },
            {
                "name": "HR",
                "companies": [
                    {
                        "name": "ConsultingCo",
                        "employees": [],
                        "headquarters": "not an object"
                    }
                ]
            }
        ]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Organization>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 4);

    EXPECT_TRUE(std::holds_alternative<missing_field_t>(errors[0].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[0].e).field, "name");
    EXPECT_EQ(errors[0].path, "departments[0].companies[0]");
    EXPECT_FALSE(errors[0].type.empty());

    expect_unexpected_integer_kind_at_path(errors[1], "departments[0].companies[0].employees[0].name", kind_e::String);

    EXPECT_TRUE(std::holds_alternative<validation_error_t>(errors[2].e));
    EXPECT_EQ(errors[2].path, "departments[0].companies[0].employees[0].address.house_number");
    EXPECT_FALSE(errors[2].type.empty());

    EXPECT_TRUE(std::holds_alternative<unexpected_kind_t>(errors[3].e));
    auto& err4 = std::get<unexpected_kind_t>(errors[3].e);
    EXPECT_EQ(err4.expected, kind_e::Object);
    EXPECT_EQ(err4.got, kind_e::String);
    EXPECT_EQ(errors[3].path, "departments[1].companies[0].headquarters");
    EXPECT_FALSE(errors[3].type.empty());
}

TEST(ErrorCollection, DuplicateErrorInSet)
{
    std::string json_str = R"({
        "title": "MyProject",
        "tags": [
            {"name": "backend"},
            {"name": "frontend"},
            {"name": "backend"},
            {"name": "mobile"},
            {"name": "frontend"}
        ]
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Project>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 2);

    EXPECT_TRUE(std::holds_alternative<duplicate_error_t>(errors[0].e));
    EXPECT_EQ(errors[0].path, "tags[2]");
    EXPECT_FALSE(errors[0].type.empty());

    EXPECT_TRUE(std::holds_alternative<duplicate_error_t>(errors[1].e));
    EXPECT_EQ(errors[1].path, "tags[4]");
    EXPECT_FALSE(errors[1].type.empty());
}

TEST(ErrorCollection, ErrorsInMapValues)
{
    std::string json_str = R"({
        "name": "AppConfig",
        "settings": {
            "database": {
                "value": "postgresql"
            },
            "cache": {
                "val": "redis"
            },
            "logging": {
                "value": 123
            }
        }
    })";

    std::vector<parse_error_info> errors;
    auto result = from_json_str<Configuration>(json_str, errors);

    EXPECT_FALSE(result.has_value());
    ASSERT_EQ(errors.size(), 2);

    // the order of the errors is not deterministic
    std::sort(errors.begin(), errors.end(), [](const auto& a, const auto& b) {
        return a.path < b.path;
    });

    EXPECT_TRUE(std::holds_alternative<missing_field_t>(errors[0].e));
    EXPECT_EQ(std::get<missing_field_t>(errors[0].e).field, "value");
    EXPECT_EQ(errors[0].path, "settings.cache");
    EXPECT_FALSE(errors[0].type.empty());

    expect_unexpected_integer_kind_at_path(errors[1], "settings.logging.value", kind_e::String);
}

TEST(ErrorException, MultipleErrorsFullMessage)
{
    std::string json_str = R"({"name":"Alice","age":30,"address":{"street":"Main St"}})";

    try {
        auto result = from_json_str<Person>(json_str);
        FAIL() << "Expected exception to be thrown";
    } catch (const error& e) {
        std::string expected = R"(Fail parse `{"name":"Alice","age":30,"address":{"street":"Main St"}}` to `Person`. Got errors: [(`e`: (`nio::formats::json::missing_field_t`: (`field`: house_number)), `path`: address, `type`: Address)])";

        EXPECT_EQ(std::string(e.what()), expected);
    }
}

TEST(ErrorCollection, SyntaxError)
{
    std::vector<parse_error_info> errors { { .e = validation_error_t {}, .path = "stale", .type = {} } };
    std::optional<std::vector<int>> result;

    EXPECT_NO_THROW(result = from_json_str<std::vector<int>>("[1,", errors));

    EXPECT_EQ(result, std::nullopt);
    ASSERT_EQ(errors.size(), 1);
    EXPECT_TRUE(std::holds_alternative<syntax_error_t>(errors[0].e));
    EXPECT_EQ(errors[0].path, "");
    EXPECT_FALSE(errors[0].type.empty());
}

TEST(ErrorCollection, PassesParseOptions)
{
    const std::string deep = std::string(33, '[') + std::string(33, ']');
    std::vector<parse_error_info> errors;

    const bool rejected = !from_json_str<value>(deep, errors).has_value();
    const bool accepted = from_json_str<value>(deep, errors, { .max_depth = 33 }).has_value();

    EXPECT_EQ((std::pair { rejected, accepted }), (std::pair { true, true }));
    EXPECT_NO_THROW(from_json_str<value>(deep, { .max_depth = 33 }));
}
