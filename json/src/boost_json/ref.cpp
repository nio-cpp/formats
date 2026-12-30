#include "nio/formats/json/ref.hpp"

#include <nio/core/invariant.hpp>
#include <nio/core/unreachable.hpp>

#include <boost/json.hpp>

#include "nio/formats/json/error.hpp"
#include "nio/formats/json/impl/boost_json.hpp"
#include "nio/formats/json/value.hpp"

namespace nio::formats::json
{

namespace
{
    kind_e convert_kind(boost::json::kind k)
    {
        switch (k) {

            case boost::json::kind::null:
                return kind_e::Null;
            case boost::json::kind::bool_:
                return kind_e::Boolean;
            case boost::json::kind::int64:
                return kind_e::Int64;
            case boost::json::kind::uint64:
                return kind_e::UInt64;
            case boost::json::kind::double_:
                return kind_e::Floating;
            case boost::json::kind::string:
                return kind_e::String;
            case boost::json::kind::array:
                return kind_e::Array;
            case boost::json::kind::object:
                return kind_e::Object;
        }

        nio::core::unreachable();
    }

    cref make_const_view(const boost::json::value& v)
    {
        return cref { (void*) &v };
    }

    ref make_view(boost::json::value& v)
    {
        return ref { (void*) &v };
    }

    array_iterator make_array_iterator(boost::json::array::iterator i)
    {
        using native_t = boost::json::array::iterator;
        using result_t = array_iterator;

        static_assert(sizeof(native_t) == sizeof(result_t));
        static_assert(std::is_trivially_copy_constructible_v<native_t>);
        static_assert(alignof(native_t) == alignof(result_t));

        result_t o;
        o._pimpl = std::bit_cast<decltype(o._pimpl)>(i);
        return o;
    }

    const_array_iterator make_const_array_iterator(boost::json::array::const_iterator i)
    {
        using native_t = boost::json::array::const_iterator;
        using result_t = const_array_iterator;

        static_assert(sizeof(native_t) == sizeof(result_t));
        static_assert(std::is_trivially_copy_constructible_v<native_t>);
        static_assert(alignof(native_t) == alignof(result_t));

        result_t o;
        o._pimpl = std::bit_cast<decltype(o._pimpl)>(i);
        return o;
    }

    object_iterator make_object_iterator(boost::json::object::iterator i)
    {
        using native_t = boost::json::object::iterator;
        using result_t = object_iterator;

        static_assert(sizeof(native_t) == sizeof(result_t));
        static_assert(std::is_trivially_copy_constructible_v<native_t>);
        static_assert(alignof(native_t) == alignof(result_t));

        result_t o;
        o._pimpl = std::bit_cast<decltype(o._pimpl)>(i);
        return o;
    }

    const_object_iterator make_const_object_iterator(boost::json::object::const_iterator i)
    {
        using native_t = boost::json::object::const_iterator;
        using result_t = const_object_iterator;

        static_assert(sizeof(native_t) == sizeof(result_t));
        static_assert(std::is_trivially_copy_constructible_v<native_t>);
        static_assert(alignof(native_t) == alignof(result_t));

        result_t o;
        o._pimpl = std::bit_cast<decltype(o._pimpl)>(i);
        return o;
    }

    const boost::json::value null_json_value_;

    cref null_json_value()
    {
        return cref { (void*) &null_json_value_ };
    }

    std::string_view native_as_string(const boost::json::value& json)
    {
        auto& s = json.as_string();
        return { s.data(), s.size() };
    }

    int64_t native_as_int64(const boost::json::value& json)
    {
        return json.as_int64();
    }

    int64_t native_as_uint64(const boost::json::value& json)
    {
        return json.as_uint64();
    }

    int64_t native_as_bool(const boost::json::value& json)
    {
        return json.as_bool();
    }

    double native_as_floating(const boost::json::value& json)
    {
        return json.as_double();
    }

    auto& native_as_array(boost::json::value& json)
    {
        return json.as_array();
    }

    auto& native_as_object(boost::json::value& json)
    {
        return json.as_object();
    }

    auto& native_as_array(const boost::json::value& json)
    {
        return json.as_array();
    }

    auto& native_as_object(const boost::json::value& json)
    {
        return json.as_object();
    }
}

kind_e cref::kind() const noexcept
{
    NIO_INVARIANT(_pimpl);
    return convert_kind(as_native().kind());
}

#define check_type(X)                                                                                                              \
    if (kind() != nio::formats::json::kind_e::X) {                                                                                 \
        throw nio::formats::json::error("Unexpected type `{}` in `{}`", kind(), std::source_location().current().function_name()); \
    }

std::string_view cref::as_string() const
{
    check_type(String);
    if (!is_string()) {
        throw nio::formats::json::error("Unexpected type in as_string(): `{}`", to_string(kind()));
    }
    return native_as_string(as_native());
}

int64_t cref::as_int64() const
{
    check_type(Int64);
    if (!is_int64()) {
        throw nio::formats::json::error("Unexpected type in as_int64(): `{}`", to_string(kind()));
    }
    return native_as_int64(as_native());
}

uint64_t cref::as_uint64() const
{
    check_type(UInt64);
    return native_as_uint64(as_native());
}

bool cref::as_bool() const
{
    check_type(Boolean);
    return native_as_bool(as_native());
}

double cref::as_floating() const
{
    check_type(Floating);
    return native_as_floating(as_native());
}

std::string cref::serialize() const
{
    return boost::json::serialize(as_native());
}

cref cref::operator[](std::size_t idx) const
{
    check_type(Array);
    if (idx >= array_size()) {
        throw nio::formats::json::error("Unexpected size in operator[]({}): {}", idx, array_size());
    }
    return make_const_view(native_as_array(as_native())[idx]);
}

cref cref::operator[](std::string_view key) const
{
    check_type(Object);
    const boost::json::object& o = native_as_object(as_native());
    auto it = o.find(key);
    if (it != o.end()) {
        return make_const_view(it->value());
    } else {
        return null_json_value();
    }
}

bool cref::contains(std::string_view key) const
{
    check_type(Object);
    return native_as_object(as_native()).contains(key);
}

bool operator==(const cref& lhs, const cref& rhs) noexcept
{
    return lhs.as_native() == rhs.as_native();
}

std::size_t cref::object_size() const
{
    check_type(Object);
    return native_as_object(as_native()).size();
}

std::size_t cref::array_size() const
{
    check_type(Array);
    return native_as_array(as_native()).size();
}

const_object_iterator cref::object_begin() const
{
    check_type(Object);
    return make_const_object_iterator(native_as_object(as_native()).begin());
}

const_object_iterator cref::object_end() const
{
    check_type(Object);
    return make_const_object_iterator(native_as_object(as_native()).end());
}

const_array_iterator cref::array_begin() const
{
    check_type(Array);
    return make_const_array_iterator(native_as_array(as_native()).begin());
}

const_array_iterator cref::array_end() const
{
    check_type(Array);
    return make_const_array_iterator(native_as_array(as_native()).end());
}

object_iterator ref::object_begin() const
{
    check_type(Object);
    return make_object_iterator(native_as_object(as_native()).begin());
}

object_iterator ref::object_end() const
{
    check_type(Object);
    return make_object_iterator(native_as_object(as_native()).end());
}

array_iterator ref::array_begin() const
{
    check_type(Array);
    return make_array_iterator(native_as_array(as_native()).begin());
}

array_iterator ref::array_end() const
{
    check_type(Array);
    return make_array_iterator(native_as_array(as_native()).end());
}

ref ref::operator[](std::string_view key) const
{
    check_type(Object);

    boost::json::object& o = native_as_object(as_native());

    if (!contains(key)) {
        o.emplace(key, boost::json::value {});
    }

    return make_view(o.find(key)->value());
}

void ref::reserve(std::size_t size) const
{
    check_type(Array);

    boost::json::array& a = native_as_array(as_native());

    a.reserve(size);
}

ref ref::emplace_back(value new_val) const
{
    check_type(Array);

    boost::json::array& a = native_as_array(as_native());
    boost::json::value& jv = *(boost::json::value*) &new_val;

    return ref(&a.emplace_back(std::move(jv)));
}

ref::ref(value& v)
    : _pimpl(&v)
{
}

const ref& ref::operator=(const value& v) const&
{
    as_native() = (const boost::json::value&) v;
    return *this;
}

const ref& ref::operator=(value&& v) const& noexcept
{
    as_native() = (boost::json::value&&) v;
    return *this;
}

void ref::store(cref v) const
{
    as_native() = v.as_native();
}

array_iterator::It& array_iterator::operator++(pre)
{
    auto it = std::bit_cast<boost::json::array::iterator>(_pimpl);
    ++it;
    *this = make_array_iterator(it);
    return *this;
}

const_array_iterator::It& const_array_iterator::operator++(pre)
{
    auto it = std::bit_cast<boost::json::array::iterator>(_pimpl);
    ++it;
    *this = make_const_array_iterator(it);
    return *this;
}

object_iterator::It& object_iterator::operator++(pre)
{
    auto it = std::bit_cast<boost::json::object::iterator>(_pimpl);
    ++it;
    *this = make_object_iterator(it);
    return *this;
}

const_object_iterator::It& const_object_iterator::operator++(pre)
{
    auto it = std::bit_cast<boost::json::object::const_iterator>(_pimpl);
    ++it;
    *this = make_const_object_iterator(it);
    return *this;
}

cref const_array_iterator::operator*()
{
    auto it = std::bit_cast<boost::json::array::const_iterator>(_pimpl);
    return make_const_view(*it);
}

ref array_iterator::operator*()
{
    auto it = std::bit_cast<boost::json::array::iterator>(_pimpl);
    return make_view(*it);
}

object_pair object_iterator::operator*() const
{
    auto it = std::bit_cast<boost::json::object::iterator>(_pimpl);
    auto& [k, v] = *it;
    return object_pair {
        .key = { k.data(), k.size() },
        .value = make_view(v)
    };
}

const_object_pair const_object_iterator::operator*() const
{
    auto it = std::bit_cast<boost::json::object::const_iterator>(_pimpl);
    auto& [k, v] = *it;
    return const_object_pair {
        .key = { k.data(), k.size() },
        .value = make_const_view(v)
    };
}

bool const_array_iterator::operator==(const It& iterator) const
{
    auto lhs = std::bit_cast<boost::json::array::const_iterator>(_pimpl);
    auto rhs = std::bit_cast<boost::json::array::const_iterator>(iterator._pimpl);

    return lhs == rhs;
}

bool array_iterator::operator==(const It& iterator) const
{
    auto lhs = std::bit_cast<boost::json::array::iterator>(_pimpl);
    auto rhs = std::bit_cast<boost::json::array::iterator>(iterator._pimpl);

    return lhs == rhs;
}

bool object_iterator::operator==(const It& iterator) const
{
    auto lhs = std::bit_cast<boost::json::object::iterator>(_pimpl);
    auto rhs = std::bit_cast<boost::json::object::iterator>(iterator._pimpl);

    return lhs == rhs;
}

bool const_object_iterator::operator==(const It& iterator) const
{
    auto lhs = std::bit_cast<boost::json::object::const_iterator>(_pimpl);
    auto rhs = std::bit_cast<boost::json::object::const_iterator>(iterator._pimpl);

    return lhs == rhs;
}

}
