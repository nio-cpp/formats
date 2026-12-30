#pragma once

#include "nio/core/invariant.hpp"
#include "nio/core/meta/name_type.hpp"
#include "nio/formats/json/error.hpp"
#include "nio/formats/json/path.hpp"
#include "nio/formats/json/ref.hpp"
#include "nio/formats/json/value.hpp"

namespace nio::formats::json
{

#define FWD(X) std::forward<decltype(X)>(X)

template <typename T>
void validate_error(const path_t& p, auto&& handler)
{
    FWD(handler)(p, core::name_of_type_v<T>, validation_error_t {});
}

template <typename T>
void unexpected_kind_error(cref json, const path_t& p, auto&& handler, kind_e expected_type)
{
    FWD(handler)(p, core::name_of_type_v<T>, unexpected_kind_t { json.kind(), expected_type });
}

template <typename T>
void duplicate_error(const path_t& p, auto&& handler)
{
    FWD(handler)(p, core::name_of_type_v<T>, duplicate_error_t {});
}

template <typename T>
void missing_field_error(std::string_view field, const path_t& p, auto&& handler)
{
    FWD(handler)(p, core::name_of_type_v<T>, missing_field_t { field });
}

template <typename T>
bool expect_type(cref json, const path_t& p, auto&& handler, kind_e expected_type)
{
    if (json.kind() == expected_type) {
        return true;
    }

    unexpected_kind_error<T>(json, p, FWD(handler), expected_type);

    return false;
}

template <typename T>
bool expect_object(cref json, const path_t& p, auto&& handler)
{
    return expect_type<T>(json, p, FWD(handler), kind_e::Object);
}

template <typename T>
bool expect_array(cref json, const path_t& p, auto&& handler)
{
    return expect_type<T>(json, p, FWD(handler), kind_e::Array);
}

template <typename T>
bool expect_string(cref json, const path_t& p, auto&& handler)
{
    return expect_type<T>(json, p, FWD(handler), kind_e::String);
}

template <typename T>
bool expect_floating(cref json, const path_t& p, auto&& handler)
{
    return expect_type<T>(json, p, FWD(handler), kind_e::Floating);
}

template <typename T>
bool expect_boolean(cref json, const path_t& p, auto&& handler)
{
    return expect_type<T>(json, p, FWD(handler), kind_e::Boolean);
}

inline void emplace_object(ref json)
{
    NIO_INVARIANT(json.is_object() || json.is_null());
    if (json.is_null())
        json = value::object();
}

inline void emplace_array(ref json)
{
    NIO_INVARIANT(json.is_array() || json.is_null());
    if (json.is_null())
        json = value::array();
}

#undef FWD

}
