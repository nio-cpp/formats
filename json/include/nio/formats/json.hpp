#pragma once

#include <string>
#include <string_view>

#include <nio/core/string/formatters.hpp>

#include "nio/formats/json/reader.hpp"
#include "nio/formats/json/ref.hpp"
#include "nio/formats/json/value.hpp"
#include "nio/formats/json/writer.hpp"

namespace nio::formats::json
{

namespace details
{

    template <typename T>
    [[noreturn]] void throw_syntax_error(std::string_view json)
    {
        throw error("Fail parse `{}`. Syntax error", json);
    }

    template <typename T>
    [[noreturn]] void throw_error(std::string_view json, const std::vector<parse_error_info>& errors)
    {
        throw error("Fail parse `{}` to `{}`. Got errors: {}", json, core::name_of_type_v<T>, errors);
    }

    template <typename T>
    [[noreturn]] void throw_error(cref json, const std::vector<parse_error_info>& errors)
    {
        throw_error<T>(json.debug_pretty_serialize(), errors);
    }

} // namespace details

struct parse_t
{
    value operator()(std::string_view json, parse_options_t options = {}) const;

    friend value operator|(std::string_view json, parse_t fn)
    {
        return fn(json);
    }
};

template <typename T>
struct from_json_t
{
    T operator()(cref json) const;
    std::optional<T> operator()(cref json, std::vector<parse_error_info>& errors) const;

    friend T operator|(cref json, from_json_t fn)
    {
        return fn(json);
    }
};

template <typename T>
struct from_json_str_t
{
    T operator()(std::string_view json, parse_options_t options = {}) const;
    std::optional<T> operator()(std::string_view json, std::vector<parse_error_info>& errors, parse_options_t options = {}) const;

    friend T operator|(std::string_view json, from_json_str_t fn)
    {
        return fn(json);
    }
};

struct to_json_t
{
    template <typename T>
    value operator()(const T& t) const;

    template <typename T>
    friend value operator|(const T& t, to_json_t fn)
    {
        return fn(t);
    }
};

struct to_json_str_t
{
    template <typename T>
    std::string operator()(const T& t) const;

    template <typename T>
    friend std::string operator|(const T& t, to_json_str_t fn)
    {
        return fn(t);
    }
};

struct to_pretty_json_t
{
    template <typename T>
    std::string operator()(const T& t) const;

    template <typename T>
    friend std::string operator|(const T& t, to_pretty_json_t fn)
    {
        return fn(t);
    }
};

struct to_debug_pretty_json_t
{
    template <typename T>
    std::string operator()(const T& t) const;

    template <typename T>
    friend std::string operator|(const T& t, to_debug_pretty_json_t fn)
    {
        return fn(t);
    }
};
/*
Parses a JSON string into a json::value.
Throws on syntax error.

    parse({"x":1}) -> value
    {"x":1} | parse -> value
*/
inline constexpr parse_t parse {};

/*
Parse JSON into C++ type T.

Collects all type conversion errors of the document; invalid JSON syntax throws immediately.

Throws: core::error with all accumulated errors, or on invalid JSON syntax

    from_json<std::vector<int>>(v) -> std::vector<int>
    v | from_json<std::vector<int>> -> std::vector<int>

    from_json<int>(v, errors) -> std::optional<int>
*/
template <typename T>
inline constexpr from_json_t<T> from_json {};

/*
Parse JSON string into C++ type T, throwing on any errors after full validation.

Convenience wrapper that parses the JSON string first, then deserializes with full
error collection before throwing. Throws on both JSON syntax errors and accumulated
type conversion errors.

Overload with errors vector collects all errors without throwing.
Returns nullopt if any occurred.

    from_json_str<std::vector<int>>("[1,2,3]") -> std::vector<int>
    "[1,2,3]" | from_json_str<std::vector<int>> -> std::vector<int>

    from_json_str<int>("not an int", errors) -> std::nullopt
    from_json_str<tree>(text, { .max_depth = 128 }) -> tree
*/
template <typename T>
inline constexpr from_json_str_t<T> from_json_str {};

/*
Serialize C++ object to JSON value.

T needs a writer<T> specialization.

    to_json(std::vector<int>{1,2,3}) -> [1,2,3]
    std::vector<int>{1,2,3} | to_json -> [1,2,3]
*/
inline constexpr to_json_t to_json {};

/*
Serialize C++ object to JSON string.

Convenience wrapper that converts to JSON then stringifies the result.

    to_json_str(std::vector<int>{1,2}) -> [1,2]
    std::vector<int>{1,2} | to_json_str -> [1,2]
*/
inline constexpr to_json_str_t to_json_str {};

/*
Serialize C++ object to pretty-printed JSON string.

    to_pretty_json(u) -> {
                           "name" : "Mark"
                         }
    u | to_pretty_json -> (same)
*/
inline constexpr to_pretty_json_t to_pretty_json {};

/*
Serialize C++ object to pretty-printed JSON string with type annotations for debugging.

    to_debug_pretty_json(p) -> {
                                 "x" : 1,
                                 "y" : 2
                               }
    p | to_debug_pretty_json -> (same)
*/
inline constexpr to_debug_pretty_json_t to_debug_pretty_json {};

} // namespace nio::formats::json

#include "nio/formats/json/json_impl.hpp"
