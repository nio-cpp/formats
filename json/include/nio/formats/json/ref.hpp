#pragma once

#include <array>
#include <concepts>
#include <cstdint>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>

#include <nio/core/invariant.hpp>

#include "nio/formats/json/consts.hpp"
#include "nio/formats/json/kind.hpp"
#include "nio/formats/json/traits.hpp"

namespace nio::formats::json
{

using pre = void;
using post = int;

struct value;
struct value_init;

struct object_iterator;
struct array_iterator;
struct const_object_iterator;
struct const_array_iterator;

struct ref;

/*
Non-owning const reference to a JSON value.

A lightweight view into a JSON document that doesn't own the underlying data. All read
operations (querying type, extracting values, navigating structure) are available, but
mutation is prohibited.

The reference remains valid only as long as the underlying value exists. Copying is cheap -
just pointer semantics. Use this for passing JSON through APIs without ownership transfer.

Array access:
- operator[](size_t) throws if not an array or index out of bounds
- as_array() returns a range of cref elements for iteration: `for (cref elem : json.as_array())`
- array_begin()/array_end() provide iterator pair access

Object access:
- operator[](string_view) throws if not an object; returns a global null cref if key is missing
- as_object() returns a range of [string_view key, cref value] pairs: `for (auto [k, v] : json.as_object())`
- contains(key) checks for key existence without throwing
- object_begin()/object_end() provide iterator pair access

Deserialization:
- as<T>() deserializes to type T using immediately_throw_handler (fails on first error, unlike from_json)

Implementation note: Wraps boost::json via type erasure. Call
as_native() to access the underlying library type (requires including the corresponding
impl header: impl/boost_json.hpp).
*/
struct cref
{
    explicit cref(void* v)
        : _pimpl(v)
    {
        NIO_INVARIANT(v != nullptr);
    }
    cref(const value& v);
    cref(const cref&) = default;
    cref(const ref&);

    kind_e kind() const noexcept;

    const auto& as_native() const;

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

    auto as_object();
    auto as_array();

    template <typename T>
    T as(); // include <nio/formats/json/reader.hpp>

    std::string serialize() const;
    std::string pretty_serialize(std::string_view indent = "  ") const;
    std::string debug_pretty_serialize(std::string_view indent = "  ") const;

    cref operator[](std::size_t idx) const;
    cref operator[](std::string_view key) const;

    std::size_t object_size() const;
    std::size_t array_size() const;

    bool contains(std::string_view key) const;

    const_object_iterator object_begin() const;
    const_object_iterator object_end() const;

    const_array_iterator array_begin() const;
    const_array_iterator array_end() const;

    void* _pimpl = nullptr;
};

bool operator==(const cref& lhs, const cref& rhs) noexcept;

/*
Non-owning mutable reference to a JSON value, valid while the value exists.
Implicitly converts to cref.

NOTE: mutators such as operator= are const: the reference keeps pointing at the same value.

Array access:
- operator[](size_t) throws if not an array or index out of bounds
- as_array() returns a range of ref elements for mutation: `for (ref elem : json.as_array())`
- emplace_back(value) appends an element to arrays
- reserve(size) pre-allocates array capacity

Object access:
- operator[](string_view) throws if not an object; creates a null field if key is missing (non-const only)
- as_object() returns a range of [string_view key, ref value] pairs: `for (auto [k, v] : json.as_object())`
- contains(key) checks for key existence
- Assignment to missing keys auto-creates fields: `json["new_key"] = 42`

Deserialization:
- as<T>() deserializes to type T using immediately_throw_handler (fails on first error)

Call as_native() to access the boost::json value (requires including impl/boost_json.hpp).
*/
struct ref
{
    explicit ref(void* v)
        : _pimpl(v)
    {
        NIO_INVARIANT(v != nullptr);
    }

    ref(value& v);
    ref(const ref& v) = default;

    const ref& operator=(const value& v) const&;
    const ref& operator=(value&& v) const& noexcept;

    const ref& operator=(std::nullopt_t) const&;
    const ref& operator=(std::nullptr_t) const& = delete;
    const ref& operator=(std::int64_t) const&;
    const ref& operator=(std::uint64_t) const&;

    template <is_bool B>
    const ref& operator=(B b) const&
    {
        store(b);
        return *this;
    }

    const ref& operator=(std::string_view) const&;

    const ref& operator=(const char* s) const&
    {
        if (s) {
            return *this = std::string_view(s);
        }
        return *this = std::nullopt;
    }

    const ref& operator=(double) const&;

    template <std::signed_integral I>
    const ref& operator=(I i) const&
    {
        return *this = std::int64_t(i);
    }

    template <unsigned_integral I>
    const ref& operator=(I i) const&
    {
        return *this = std::uint64_t(i);
    }

    void store(cref v) const;
    void store(bool b) const;

    kind_e kind() const noexcept;

    cref as_const() const noexcept;
    auto& as_native() const;

    bool is_object() const noexcept;
    bool is_array() const noexcept;
    bool is_null() const noexcept;
    bool is_string() const noexcept;
    bool is_int64() const noexcept;
    bool is_uint64() const noexcept;
    bool is_bool() const noexcept;
    bool is_floating() const noexcept;

    std::string_view as_string() const;
    std::int64_t as_int64() const;
    std::uint64_t as_uint64() const;
    bool as_bool() const;
    double as_floating() const;

    auto as_object();
    auto as_array();

    // include <nio/formats/json/reader.hpp>
    template <typename T>
    T as();

    std::string serialize() const;
    std::string pretty_serialize(std::string_view indent = "  ") const;
    std::string debug_pretty_serialize(std::string_view indent = "  ") const;

    ref operator[](std::size_t idx) const;
    ref operator[](std::string_view key) const;

    std::size_t object_size() const;
    std::size_t array_size() const;

    bool contains(std::string_view key) const;
    void reserve(std::size_t size) const;
    ref emplace_back(value v) const;
    ref emplace_back(value_init v) const;

    object_iterator object_begin() const;
    object_iterator object_end() const;

    array_iterator array_begin() const;
    array_iterator array_end() const;

    void* _pimpl = nullptr;
};

inline bool operator==(const ref& lhs, const ref& rhs) noexcept
{
    return lhs.as_const() == rhs.as_const();
}

struct const_array_iterator
{
    using It = const_array_iterator;
    using difference_type = std::ptrdiff_t;
    using value_type = cref;
    using reference = cref;
    using iterator_category = std::forward_iterator_tag;

    const_array_iterator() = default;
    const_array_iterator(const const_array_iterator&) = default;
    const_array_iterator& operator=(const const_array_iterator&) = default;

    It& operator++(pre);
    It operator++(post)
    {
        auto it = *this;
        ++*this;
        return it;
    }
    cref operator*();

    bool operator==(const It& iterator) const;

    alignas(void*) std::array<char, sizeof(void*)> _pimpl {};
};

struct array_iterator
{
    using It = array_iterator;
    using difference_type = std::ptrdiff_t;
    using value_type = ref;
    using reference = ref;
    using iterator_category = std::forward_iterator_tag;

    array_iterator() = default;
    array_iterator(const array_iterator&) = default;
    array_iterator& operator=(const array_iterator&) = default;

    It& operator++(pre);
    It operator++(post)
    {
        auto it = *this;
        ++*this;
        return it;
    }
    ref operator*();

    bool operator==(const It& iterator) const;

    alignas(void*) std::array<char, sizeof(void*)> _pimpl {};
};

struct object_pair
{
    std::string_view key;
    ref value;
};

struct const_object_pair
{
    std::string_view key;
    cref value;
};

struct object_iterator
{
    using It = object_iterator;
    using difference_type = std::ptrdiff_t;
    using value_type = object_pair;
    using reference = object_pair;
    using iterator_category = std::forward_iterator_tag;

    object_iterator() = default;
    object_iterator(const object_iterator&) = default;
    object_iterator& operator=(const object_iterator&) = default;

    It& operator++(pre);
    It operator++(post)
    {
        auto it = *this;
        ++*this;
        return it;
    }
    object_pair operator*() const;

    bool operator==(const It& iterator) const;

    alignas(void*) std::array<char, sizeof(void*)> _pimpl {};
};

struct const_object_iterator
{
    using It = const_object_iterator;
    using difference_type = std::ptrdiff_t;
    using value_type = const_object_pair;
    using reference = const_object_pair;
    using iterator_category = std::forward_iterator_tag;

    const_object_iterator() = default;
    const_object_iterator(const const_object_iterator&) = default;
    const_object_iterator& operator=(const const_object_iterator&) = default;

    It& operator++(pre);
    It operator++(post)
    {
        auto it = *this;
        ++*this;
        return it;
    }
    const_object_pair operator*() const;

    bool operator==(const It& iterator) const;

    alignas(void*) std::array<char, sizeof(void*)> _pimpl {};
};

inline auto cref::as_object()
{
    return std::ranges::subrange(object_begin(), object_end());
}

inline auto cref::as_array()
{
    return std::ranges::subrange(array_begin(), array_end());
}

inline auto ref::as_object()
{
    return std::ranges::subrange(object_begin(), object_end());
}

inline auto ref::as_array()
{
    return std::ranges::subrange(array_begin(), array_end());
}

}
