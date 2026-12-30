#pragma once

#include <map>
#include <set>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <variant>

#include <pfr/core_name.hpp>

#include "nio/core/ip/ipv4.hpp"
#include "nio/core/ip/ipv4_subnet.hpp"
#include "nio/core/ip/ipv6.hpp"
#include "nio/core/log/serialize.hpp"
#include "nio/core/meta/matcher.hpp"
#include "nio/core/meta/oneof.hpp"
#include "nio/core/meta/required_optional.hpp"
#include "nio/core/meta/traits.hpp"
#include "nio/core/meta/visit_index.hpp"
#include "nio/core/string/duration_utils.hpp"
#include "nio/formats/json/error.hpp"
#include "nio/formats/json/ref.hpp"
#include "nio/formats/json/utils.hpp"
#include "nio/formats/json/value.hpp"

namespace nio::formats::json
{

#define FWD(X) std::forward<decltype(X)>(X)

/*
Customization point for JSON deserialization of type T.

Specialize this type to define how T should be parsed from JSON. The primary interface
is the static `read()` method that extracts data from a JSON view into the output object.

Optional field handling:
Define `using is_optional = void;` in your specialization to mark T as optional when used
as an aggregate field. This suppresses missing_field errors during object parsing - if the
JSON field is absent, the field is simply left unchanged rather than reporting an error.

Example:
template <>
struct reader<std::optional<int>> {
    using is_optional = void;  // Won't error if field is missing

    static void read(cref json, std::optional<int>& out, const path_t& p, auto&& handler) {
        // ... implementation
    }
};

Without is_optional, missing fields trigger missing_field_t errors through the handler.
*/
template <typename T>
struct reader
{ /* ... */
};

// Concept `has_reader` checks if a specialization of `reader<T>` exists
// and correctly provides a static `read` method that can read from
// `value` into an instance of `T`.
template <typename T>
concept has_reader = requires(cref json, T& out, const path_t& p) {
    reader<T>::read(json, out, p, immediately_throw_handler {});
};

// Checks if `reader<T>::read` exists but is non-static.
template <typename T>
concept has_non_static_reader = requires(reader<T> r, cref json, T& out, const path_t& p) {
    r.read(json, out, p, immediately_throw_handler {});
};

// Checks if `reader<T>::read` loses const qualifiers.
template <typename T>
concept has_reader_const_qualifier_loss = requires(reader<T> r, ref json, T& out, path_t& p) {
    r.read(json, out, p, immediately_throw_handler {});
};

template <typename T>
concept optional_reader = requires {
    typename reader<T>::is_optional;
};

template <typename T>
void read_from(cref v, T& out, const path_t& p, auto&& handler)
{
    if constexpr (has_reader<T>) {
        reader<T>::read(v, out, std::move(p), FWD(handler));
    } else if constexpr (has_non_static_reader<T>) {
        static_assert(has_reader<T>, "reader<T>::read must be declared as static.");
    } else if constexpr (has_reader_const_qualifier_loss<T>) {
        static_assert(has_reader<T>, "reader<T>::read must preserve const qualifiers.");
    } else {
        reader<T>::read(v, out, std::move(p), FWD(handler));
    }
}

template <typename T>
T ref::as()
{
    return as_const().as<T>();
}

template <typename T>
T cref::as()
{
    path_t::value_type v;

    T out {};
    read_from(*this, out, path_t { v }, immediately_throw_handler {});

    return out;
}

template <typename T>
T value::as()
{
    return as_const_ref().as<T>();
}

template <>
struct reader<value>
{
    static void read(cref json, value& out, const path_t& /*p*/, auto&& /*handler*/)
    {
        out = json;
    }
};

template <>
struct reader<std::string>
{
    static void read(cref json, std::string& out, const path_t& p, auto&& handler)
    {
        if (!expect_string<std::string>(json, p, FWD(handler))) {
            return;
        }
        out = std::string(json.as_string());
    }
};

template <std::integral T>
struct reader<T>
{
    static void read(cref json, T& out, const path_t& p, auto&& handler)
    {
        if (json.is_int64()) {
            std::int64_t from = json.as_int64();
            if (!std::in_range<T>(from)) {
                validate_error<T>(p, FWD(handler));
                return;
            }
            out = from;
        } else if (json.is_uint64()) {
            std::uint64_t from = json.as_uint64();
            if (!std::in_range<T>(from)) {
                validate_error<T>(p, FWD(handler));
                return;
            }
            out = from;
        } else {
            unexpected_kind_error<T>(json, p, FWD(handler), std::unsigned_integral<T> ? kind_e::UInt64 : kind_e::Int64);
        }
    }
};

template <>
struct reader<double>
{
    static void read(cref json, double& out, const path_t& p, auto&& handler)
    {
        if (!expect_floating<double>(json, p, FWD(handler))) {
            return;
        }

        out = json.as_floating();
    }
};

template <>
struct reader<bool>
{
    static void read(cref json, bool& out, const path_t& p, auto&& handler)
    {
        if (!expect_boolean<bool>(json, p, FWD(handler))) {
            return;
        }

        out = json.as_bool();
    }
};

template <typename T>
struct reader<std::optional<T>>
{
    using is_optional = void;

    static void read(cref v, std::optional<T>& out, const path_t& p, auto&& handler)
    {
        if (v.is_null()) {
            out = std::nullopt;
            return;
        }
        read_from(v, out.emplace(), p, FWD(handler));
    }
};

// No is_optional: the key must be in the object, null is a value
template <typename T>
struct reader<core::required_optional<T>>
{
    static void read(cref v, core::required_optional<T>& out, const path_t& p, auto&& handler)
    {
        reader<std::optional<T>>::read(v, out, p, FWD(handler));
    }
};

template <typename T>
struct reader<std::vector<T>>
{
    static void read(cref json, std::vector<T>& out, const path_t& p, auto&& handler)
    {
        if (!expect_array<std::vector<T>>(json, p, FWD(handler))) {
            return;
        }

        out.reserve(json.array_size());
        for (std::size_t i = 0; cref elem : json.as_array()) {
            T value;
            proxy_handler_t proxy = proxy_handler(FWD(handler));

            read_from(elem, value, p[i], proxy);
            if (!proxy.has_errors) {
                out.emplace_back(std::move(value));
            }

            i++;
        }
    }
};

template <core::tuple_like T>
struct reader<T>
{
    static constexpr std::size_t Size = std::tuple_size_v<T>;

    static void read(cref json, T& out, const path_t& p, auto&& handler)
    {
        if (!expect_array<T>(json, p, FWD(handler))) {
            return;
        }

        if (json.array_size() != Size) {
            validate_error<T>(p, handler);
            return;
        }

        auto iter = [&]<std::size_t I>() {
            cref elem = json[I];
            auto& value = std::get<I>(out);

            read_from(elem, value, p[I], FWD(handler));
        };
        core::for_each_index<Size>(iter);
    }
};

template <typename T>
struct reader<std::set<T>>
{
    static void read(cref json, std::set<T>& out, const path_t& p, auto&& handler)
    {
        if (!expect_array<std::set<T>>(json, p, FWD(handler))) {
            return;
        }

        for (std::size_t i = 0; cref elem : json.as_array()) {
            T value;
            proxy_handler_t proxy = proxy_handler(FWD(handler));

            read_from(elem, value, p[i], proxy);

            if (!proxy.has_errors && out.emplace(std::move(value)).second == false) {
                duplicate_error<std::set<T>>(p[i], FWD(handler));
            }
            i++;
        }
    }
};

template <typename T>
struct reader<std::unordered_set<T>>
{
    static void read(cref json, std::unordered_set<T>& out, const path_t& p, auto&& handler)
    {
        if (!expect_array<std::unordered_set<T>>(json, p, FWD(handler))) {
            return;
        }

        for (std::size_t i = 0; cref elem : json.as_array()) {
            T value;
            proxy_handler_t proxy = proxy_handler(FWD(handler));

            read_from(elem, value, p[i], proxy);

            if (!proxy.has_errors && out.emplace(std::move(value)).second == false) {
                duplicate_error<std::unordered_set<T>>(p[i], FWD(handler));
            }
            i++;
        }
    }
};

template <typename T>
struct reader<std::map<std::string, T>>
{
    static void read(cref json, std::map<std::string, T>& out, const path_t& p, auto&& handler)
    {
        if (!expect_object<std::map<std::string, T>>(json, p, FWD(handler))) {
            return;
        }

        for (auto [key, elem] : json.as_object()) {
            T value;
            proxy_handler_t proxy = proxy_handler(FWD(handler));

            read_from(elem, value, p[key], proxy);

            if (!proxy.has_errors) {
                out[std::string(key)] = std::move(value);
            }
        }
    }
};

template <typename T>
struct reader<std::unordered_map<std::string, T>>
{
    static void read(cref json, std::unordered_map<std::string, T>& out, const path_t& p, auto&& handler)
    {
        if (!expect_object<std::unordered_map<std::string, T>>(json, p, FWD(handler))) {
            return;
        }

        for (auto [key, elem] : json.as_object()) {
            T value;
            proxy_handler_t proxy = proxy_handler(FWD(handler));

            read_from(elem, value, p[key], proxy);

            if (!proxy.has_errors) {
                out[std::string(key)] = std::move(value);
            }
        }
    }
};

template <core::is_scoped_enum T>
struct reader<T>
{
    static void read(cref json, T& out, const path_t& p, auto&& handler)
    {
        if (!expect_string<T>(json, p, FWD(handler))) {
            return;
        }
        std::string_view str = json.as_string();
        std::optional parsed = core::enum_parser<T>::parse(str);
        if (!parsed) {
            validate_error<T>(p, FWD(handler));
            return;
        }
        out = parsed.value();
    }
};

// A key may be missing only in the field of a reader with `is_optional`
template <typename T, typename F>
void read_field(cref json, std::string_view name, F& field_out, const path_t& p, auto&& handler)
{
    if (json.contains(name) || optional_reader<F>) {
        read_from(json[name], field_out, p[name], FWD(handler));
    } else {
        missing_field_error<T>(name, p, FWD(handler));
    }
}

template <core::aggregate T>
struct reader<T>
{
    static void read(cref json, T& out, const path_t& p, auto&& handler)
    {
        if (!expect_object<T>(json, p, FWD(handler))) {
            return;
        }

        pfr::for_each_field_with_name(out, [&]<typename F>(std::string_view name, F& field_out) {
            read_field<T>(json, name, field_out, p, FWD(handler));
        });
    }
};

template <core::oneof T>
struct reader<T>
{
    using D = core::discriminator_t<T>;

    static void read(cref json, T& out, const path_t& p, auto&& handler)
    {
        if (!expect_object<T>(json, p, FWD(handler))) {
            return;
        }
        std::string_view discriminator = T::discriminator;
        cref d_value = json[discriminator];

        if (d_value.is_null()) {
            missing_field_error<T>(discriminator, p, FWD(handler));
            return;
        }
        if (!expect_string<T>(d_value, p[discriminator], FWD(handler))) {
            return;
        }
        std::string_view d_str = d_value.as_string();
        core::emplace_by_discriminator<D>(
            d_str, out.oneof_value,
            [&](auto& sub_oneof_emplaced) {
                read_from(json, sub_oneof_emplaced, p, FWD(handler));
            },
            [&](std::string_view) {
                validate_error<T>(p, FWD(handler));
            });
        auto common_field_matcher = [&](std::string_view name, auto& field_out) {
            read_field<T>(json, name, field_out, p, FWD(handler));
        };
        // skip parse variant field, parse other fields
        auto variant_field_matcher = [&]<typename... Us>(std::string_view, std::variant<Us...>&) {};
        pfr::for_each_field_with_name(out, core::matcher(common_field_matcher, variant_field_matcher));
    }
};

template <>
struct reader<core::ipv4>
{
    static void read(cref json, core::ipv4& out, const path_t& p, auto&& handler)
    {
        if (!expect_string<core::ipv4>(json, p, FWD(handler))) {
            return;
        }
        std::string_view str = json.as_string();
        std::optional parsed = core::ipv4::parse(str);
        if (!parsed) {
            validate_error<core::ipv4>(p, FWD(handler));
            return;
        }
        out = parsed.value();
    }
};

template <>
struct reader<core::ipv6>
{
    static void read(cref json, core::ipv6& out, const path_t& p, auto&& handler)
    {
        if (!expect_string<core::ipv6>(json, p, FWD(handler))) {
            return;
        }
        std::string_view str = json.as_string();
        std::optional parsed = core::ipv6::parse(str);
        if (!parsed) {
            validate_error<core::ipv6>(p, FWD(handler));
            return;
        }
        out = parsed.value();
    }
};

template <>
struct reader<core::ipv4_subnet>
{
    static void read(cref json, core::ipv4_subnet& out, const path_t& p, auto&& handler)
    {
        if (!expect_string<std::string>(json, p, FWD(handler))) {
            return;
        }
        std::string_view str = json.as_string();
        std::optional parsed = core::ipv4_subnet::parse(str);
        if (!parsed) {
            validate_error<core::ipv4_subnet>(p, FWD(handler));
            return;
        }
        out = parsed.value();
    }
};

template <>
struct reader<core::log::level>
{
    static void read(cref json, core::log::level& out, const path_t& p, auto&& handler)
    {
        if (!expect_string<std::string>(json, p, FWD(handler))) {
            return;
        }
        std::string_view str = json.as_string();
        std::optional parsed = core::log::to_level(str);
        if (!parsed) {
            validate_error<core::log::level>(p, FWD(handler));
            return;
        }
        out = parsed.value();
    }
};

template <typename T>
    requires core::has_duration_postfix<T>
struct reader<T>
{
    static void read(cref json, T& out, const path_t& p, auto&& handler)
    {
        if (!expect_string<std::string>(json, p, FWD(handler))) {
            return;
        }
        std::string_view str = json.as_string();
        std::optional parsed = core::parse_duration<T>(str);
        if (!parsed) {
            validate_error<T>(p, FWD(handler));
            return;
        }
        out = parsed.value();
    }
};

}

#undef FWD
