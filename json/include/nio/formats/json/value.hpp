#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "nio/formats/json/consts.hpp"
#include "nio/formats/json/detail/storage.hpp"
#include "nio/formats/json/kind.hpp"
#include "nio/formats/json/ref.hpp"
#include "nio/formats/json/traits.hpp"

namespace nio::formats::json
{

struct value_init;

struct parse_options_t
{
    // Deeper documents are rejected. Raise it only for trusted input: the deeper the value, the more stack
    // recursive code over it needs
    std::size_t max_depth = consts::default_max_depth;
};

/*
Owning JSON value of any type.

operator[] and as_array()/as_object() behave as in ref for a non-const value and as in cref
for a const one.

- from<T>(obj) converts C++ object to JSON (requires including writer.hpp)
- as<T>() deserializes using immediately_throw_handler (fails on first error)

The boost::json value is stored inline (size of details::value_storage). Call as_native()
to access it (requires including impl/boost_json.hpp).
*/
struct value
{
    value();

    static value object(std::initializer_list<std::pair<std::string_view, value_init>> = {});
    static value array(std::initializer_list<value_init> = {});
    static value null();
    static value string(std::string_view);
    static value integer(std::int64_t);
    static value uinteger(std::uint64_t);
    static value boolean(bool);
    static value floating(double);

    static std::optional<value> parse(std::string_view json, parse_options_t options = {});
    /*
    The first value of `json`, whatever follows it.
        parse_prefix(R"([1, 2]); next();") -> [1, 2]
    */
    static std::optional<value> parse_prefix(std::string_view json, parse_options_t options = {});
    std::string serialize() const;
    std::string pretty_serialize(std::string_view indent = "  ") const;
    std::string debug_pretty_serialize(std::string_view indent = "  ") const;

    // include <nio/formats/json/reader.hpp>
    template <typename T>
    T as();

    // include <nio/formats/json/writer.hpp>
    template <typename U>
    static value from(const U& u);

    ref as_ref();
    cref as_const_ref() const;
    auto& as_native();
    const auto& as_native() const;

    value(const value& j);
    value(value&& j) noexcept;
    explicit value(cref v);

    explicit value(std::nullopt_t);
    value(std::nullptr_t) = delete;

    explicit value(std::int64_t);
    explicit value(std::uint64_t);

    template <is_bool U>
    explicit value(U b)
        : value()
    {
        *this = value::boolean(b);
    }

    explicit value(std::string_view);
    explicit value(const char* s);
    explicit value(double);

    template <std::signed_integral I>
    explicit value(I i)
        : value(std::int64_t(i))
    {
    }

    template <unsigned_integral I>
    explicit value(I i)
        : value(std::uint64_t(i))
    {
    }

    value& operator=(const value& j);
    value& operator=(cref v);
    value& operator=(value&& j) noexcept;

    value& operator=(std::nullopt_t);
    value& operator=(std::nullptr_t) = delete;

    template <std::signed_integral I>
    value& operator=(I i);

    template <unsigned_integral I>
    value& operator=(I i);

    template <is_bool U>
    value& operator=(U b);

    value& operator=(std::string_view sv);
    value& operator=(double);

    ~value();

    kind_e kind() const noexcept;

    bool is_object() const noexcept;
    bool is_array() const noexcept;
    bool is_null() const noexcept;
    bool is_string() const noexcept;
    bool is_int64() const noexcept;
    bool is_uint64() const noexcept;
    bool is_bool() const noexcept;
    bool is_floating() const noexcept;

    std::string_view as_string() const;
    int64_t as_int64() const;
    uint64_t as_uint64() const;
    bool as_bool() const;
    double as_floating() const;

    ref operator[](std::size_t idx);
    ref operator[](std::string_view key);

    cref operator[](std::size_t idx) const;
    cref operator[](std::string_view key) const;

    bool contains(std::string_view key) const;
    void reserve(std::size_t size);
    ref emplace_back(value v);
    ref emplace_back(value_init v);

    object_iterator object_begin();
    object_iterator object_end();
    array_iterator array_begin();
    array_iterator array_end();

    const_object_iterator object_begin() const;
    const_object_iterator object_end() const;
    const_array_iterator array_begin() const;
    const_array_iterator array_end() const;

    // range. &[key, value]
    auto as_object()
    {
        return std::ranges::subrange(object_begin(), object_end());
    }
    // range. &[key, value]
    auto as_object() const
    {
        return std::ranges::subrange(object_begin(), object_end());
    }
    // range  &[value]
    auto as_array()
    {
        return std::ranges::subrange(array_begin(), array_end());
    }
    // range  &[value]
    auto as_array() const
    {
        return std::ranges::subrange(array_begin(), array_end());
    }

    alignas(details::value_storage) std::array<char, sizeof(details::value_storage)> _pimpl;
};

template <unsigned_integral I>
inline value& value::operator=(I i)
{
    *this = value::uinteger(i);
    return *this;
}

template <std::signed_integral I>
inline value& value::operator=(I i)
{
    *this = value::integer(i);
    return *this;
}

template <is_bool U>
inline value& value::operator=(U b)
{
    *this = value::boolean(b);
    return *this;
}

// Element type of value::object()/value::array() initializer lists only: converts implicitly,
// so `{"key", 7}` and `{1, 2, 3}` need no value(...) around scalars.
struct value_init
{
    value v;

    value_init(value v)
        : v(std::move(v))
    {
    }

    value_init(cref c)
        : v(c)
    {
    }

    value_init(ref r)
        : v(r)
    {
    }

    value_init(std::nullopt_t)
        : v()
    {
    }

    value_init(std::nullptr_t) = delete;

    value_init(std::int64_t i)
        : v(i)
    {
    }

    value_init(std::uint64_t u)
        : v(u)
    {
    }

    template <is_bool B>
    value_init(B b)
        : v(b)
    {
    }

    value_init(std::string_view s)
        : v(s)
    {
    }

    template <typename S>
        requires std::convertible_to<const S&, std::string_view> && (!std::is_convertible_v<const S&, const char*>)
    value_init(const S& s)
        : v(std::string_view(s))
    {
    }

    value_init(double d)
        : v(d)
    {
    }

    template <std::signed_integral I>
    value_init(I i)
        : v(std::int64_t(i))
    {
    }

    template <unsigned_integral I>
    value_init(I i)
        : v(std::uint64_t(i))
    {
    }

    value_init(const char* s)
        : v(s)
    {
    }
};

inline bool operator==(const value& lhs, const value& rhs) noexcept
{
    return lhs.as_const_ref() == rhs.as_const_ref();
}

inline bool operator==(const cref& lhs, std::nullopt_t) noexcept
{
    return lhs.is_null();
}

template <typename T>
concept json_scalar = !std::same_as<std::remove_cvref_t<T>, std::nullptr_t>
    && (std::integral<std::remove_cvref_t<T>> || std::floating_point<std::remove_cvref_t<T>> || std::convertible_to<T, std::string_view>);

template <json_scalar T>
inline bool operator==(const cref& lhs, T&& rhs) noexcept
{
    using U = std::remove_cvref_t<T>;
    if constexpr (is_bool<U>) {
        return lhs.is_bool() && lhs.as_bool() == rhs;
    } else if constexpr (std::integral<U>) {
        if (lhs.is_int64()) {
            return std::cmp_equal(lhs.as_int64(), rhs);
        }
        return lhs.is_uint64() && std::cmp_equal(lhs.as_uint64(), rhs);
    } else if constexpr (std::floating_point<U>) {
        return lhs.is_floating() && lhs.as_floating() == rhs;
    } else if constexpr (std::is_pointer_v<U>) {
        return rhs && lhs.is_string() && lhs.as_string() == std::string_view(rhs);
    } else {
        return lhs.is_string() && lhs.as_string() == std::string_view(rhs);
    }
}

template <json_scalar T>
inline bool operator==(const value& lhs, T&& rhs) noexcept
{
    return lhs.as_const_ref() == std::forward<T>(rhs);
}

} // namespace nio::formats::json
