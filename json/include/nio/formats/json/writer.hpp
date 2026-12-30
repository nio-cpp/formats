#pragma once

#include <map>
#include <tuple>
#include <unordered_map>

#include <nio/core/ip/ipv4.hpp>
#include <nio/core/ip/ipv4_subnet.hpp>
#include <nio/core/ip/ipv6.hpp>
#include <nio/core/meta/matcher.hpp>
#include <nio/core/meta/oneof.hpp>
#include <nio/core/meta/required_optional.hpp>
#include <nio/core/meta/visit_index.hpp>

#include <pfr/core_name.hpp>

#include "nio/core/meta/traits.hpp"
#include "nio/formats/json/ref.hpp"
#include "nio/formats/json/utils.hpp"

namespace nio::formats::json
{

/*
Customization point for JSON serialization of type T.

Specialize it with a static `write()` that fills a JSON reference from the object.

Example:
template <>
struct writer<MyType> {
    static void write(ref json, const MyType& t) {
        json["field1"] = t.value;
        json["field2"] = t.name;
    }
};
*/
template <typename T>
struct writer
{ /* ... */
};

// Concept `has_writer` checks if a specialization of `writer<T>` exists
// and correctly provides a static `write` method that can write an instance of `T`
// into a `value`.
template <typename T>
concept has_writer = requires(ref json, const T& out) {
    writer<T>::write(json, out);
};

// Checks if `writer<T>::write` exists but is non-static.
template <typename T>
concept has_non_static_writer = requires(writer<T> r, ref json, const T& out) {
    r.write(json, out);
};

// Checks if `writer<T>::write` loses const qualifiers.
template <typename T>
concept has_writer_const_qualifier_loss = requires(writer<T> r, ref json, T& out) {
    r.write(json, out);
};

template <typename T>
void write_to(ref out, const T& t)
{
    if constexpr (has_writer<T>) {
        writer<T>::write(out, t);
    } else if constexpr (has_non_static_writer<T>) {
        static_assert(has_writer<T>, "writer<T>::write must be declared as static.");
    } else if constexpr (has_writer_const_qualifier_loss<T>) {
        static_assert(has_writer<T>, "writer<T>::write must preserve const qualifiers.");
    } else {
        writer<T>::write(out, t);
    }
}

// The null of a field is left out of the object when its writer defines `using is_optional = void;`
template <typename T>
concept optional_writer = requires {
    typename writer<T>::is_optional;
};

// An optional field whose value is null does not add the key
template <typename T>
void write_to(ref out, std::string_view key, const T& t)
{
    if (optional_writer<T> && !out.contains(key)) {
        value v;
        write_to(v.as_ref(), t);
        if (!v.is_null()) {
            out[key] = std::move(v);
        }
    } else {
        write_to(out[key], t);
    }
}

template <typename U>
inline value value::from(const U& u)
{
    value v;
    write_to(v.as_ref(), u);
    return v;
}

#ifdef PVS_STUDIO
#pragma pvs(push)
#pragma pvs(disable : 1001)
#endif

template <>
struct writer<value>
{
    static void write(ref json, const value& v)
    {
        json = v;
    }
};

template <>
struct writer<std::string>
{
    static void write(ref json, const std::string& str)
    {
        json = str;
    }
};

template <std::integral T>
struct writer<T>
{
    static void write(ref json, T i)
    {
        json = i;
    }
};

template <>
struct writer<bool>
{
    static void write(ref json, bool b)
    {
        json = b;
    }
};

template <>
struct writer<std::string_view>
{
    static void write(ref json, std::string_view sv)
    {
        json = sv;
    }
};

template <>
struct writer<const char*>
{
    static void write(ref json, const char* s)
    {
        json = s;
    }
};

template <std::size_t N>
struct writer<char[N]>
{
    static void write(ref json, const char (&arr)[N])
    {
        write_to(json, std::string_view(arr));
    }
};

template <std::floating_point T>
struct writer<T>
{
    static void write(ref json, const T& t)
    {
        json = t;
    }
};

template <typename T>
struct writer<std::optional<T>>
{
    using is_optional = void;

    static void write(ref json, const std::optional<T>& t)
    {
        if (t.has_value()) {
            write_to(json, t.value());
        } else
            json = value::null();
    }
};

// No is_optional: the key stays in the object with a null
template <typename T>
struct writer<core::required_optional<T>>
{
    static void write(ref json, const core::required_optional<T>& t)
    {
        writer<std::optional<T>>::write(json, t);
    }
};

template <typename... Ts>
struct writer<std::variant<Ts...>>
{
    static void write(ref json, const std::variant<Ts...>& v)
    {
        // clang-format off
        std::visit([&]<typename U>(const U& u) {
            write_to(json, u);
        },v);
        // clang-format on
    }
};

template <core::tuple_like T>
struct writer<T>
{
    static constexpr std::size_t Size = std::tuple_size_v<T>;

    static void write(ref json, const T& t)
    {
        auto ja = json::value::array();
        auto to_j = [&](const auto& arg) {
            nio::formats::json::value v {};
            write_to(v, arg);
            return v;
        };

        core::for_each_index<Size>([&]<std::size_t I>() {
            auto& elem = std::get<I>(t);
            ja.emplace_back(to_j(elem));
        });

        json = std::move(ja);
    }
};

template <typename V>
struct writer<std::map<std::string, V>>
{
    static void write(ref json, const std::map<std::string, V>& r)
    {
        emplace_object(json);
        for (const auto& [k, v] : r) {
            write_to(json, k, v);
        }
    }
};

template <typename V>
struct writer<std::unordered_map<std::string, V>>
{
    static void write(ref json, const std::unordered_map<std::string, V>& r)
    {
        emplace_object(json);
        for (const auto& [k, v] : r) {
            write_to(json, k, v);
        }
    }
};

template <std::ranges::range R>
struct writer<R>
{
    static void write(ref json, const R& r)
    {
        emplace_array(json);
        if constexpr (std::ranges::sized_range<R>) {
            json.reserve(std::ranges::size(r));
        }
        for (const auto& t : r) {
            write_to(json.emplace_back(value::null()), t);
        }
    }
};

template <core::is_scoped_enum T>
struct writer<T>
{
    static void write(ref json, const T& t)
    {
        json = to_string(t);
    }
};

template <core::aggregate T>
struct writer<T>
{
    static void write(ref json, const T& t)
    {
        emplace_object(json);
        pfr::for_each_field_with_name(t, [&](std::string_view name, auto& field) {
            write_to(json, name, field);
        });
    }
};

template <core::oneof T>
struct writer<T>
{
    using D = core::discriminator_t<T>;

    static void write(ref json, const T& out)
    {
        emplace_object(json);
        std::string_view discriminator = T::discriminator;
        json[discriminator] = to_string(out.type());
        auto common_field_matcher = [&](std::string_view name, auto& common_field) {
            write_to(json[name], common_field);
        };
        auto variant_field_matcher = [&]<typename... Us>(std::string_view, const std::variant<Us...>& variend_field) {
            auto visiter = [&](auto& present_field) {
                write_to(json, present_field);
            };
            std::visit(visiter, variend_field);
        };
        pfr::for_each_field_with_name(out, core::matcher(common_field_matcher, variant_field_matcher));
    }
};

template <>
struct writer<core::ipv4>
{
    static void write(ref json, core::ipv4 t)
    {
        json = t.to_string();
    }
};

template <>
struct writer<core::ipv6>
{
    static void write(ref json, core::ipv6 t)
    {
        json = t.to_string();
    }
};

template <>
struct writer<core::ipv4_subnet>
{
    static void write(ref json, core::ipv4_subnet t)
    {
        json = t.to_string();
    }
};

#ifdef PVS_STUDIO
#pragma pvs(pop)
#endif

} // namespace nio::formats::json
