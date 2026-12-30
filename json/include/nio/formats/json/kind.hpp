#pragma once

#include <format>
#include <string_view>

namespace nio::formats::json
{

enum struct kind_e
{
    Null,
    Array,
    Object,
    String,
    Int64,
    UInt64,
    Floating,
    Boolean
};

std::string_view to_string(kind_e) noexcept;

}

namespace std
{

template <>
struct formatter<nio::formats::json::kind_e> : formatter<std::string_view>
{
    static auto format(nio::formats::json::kind_e st, auto& ctx) -> decltype(ctx.out()) { return std::format_to(ctx.out(), "{}", to_string(st)); }
};

}
