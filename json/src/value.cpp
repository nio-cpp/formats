#include "nio/formats/json/value.hpp"

namespace nio::formats::json
{

ref value::as_ref()
{
    return ref(_pimpl.data());
}

cref value::as_const_ref() const
{
    return cref((void*) _pimpl.data());
}

value::value(std::nullopt_t)
    : value()
{
}

value::value(std::int64_t arg)
    : value()
{
    *this = value::integer(arg);
}

value::value(std::uint64_t arg)
    : value()
{
    *this = value::uinteger(arg);
}

value::value(std::string_view arg)
    : value()
{
    *this = value::string(arg);
}

value::value(const char* s)
    : value()
{
    if (s) {
        *this = value::string(s);
    }
}

value::value(double arg)
    : value()
{
    *this = value::floating(arg);
}

value& value::operator=(std::nullopt_t)
{
    *this = value::null();
    return *this;
}

value& value::operator=(std::string_view sv)
{
    *this = value::string(sv);
    return *this;
}

value& value::operator=(double d)
{
    *this = value::floating(d);
    return *this;
}

kind_e value::kind() const noexcept
{
    return as_const_ref().kind();
}

std::string value::serialize() const
{
    return as_const_ref().serialize();
}

std::string value::pretty_serialize(std::string_view indent) const
{
    return as_const_ref().pretty_serialize(indent);
}

std::string value::debug_pretty_serialize(std::string_view indent) const
{
    return as_const_ref().debug_pretty_serialize(indent);
}

bool value::is_object() const noexcept
{
    return kind() == kind_e::Object;
}

bool value::is_array() const noexcept
{
    return kind() == kind_e::Array;
}

bool value::is_null() const noexcept
{
    return kind() == kind_e::Null;
}

bool value::is_string() const noexcept
{
    return kind() == kind_e::String;
}

bool value::is_int64() const noexcept
{
    return kind() == kind_e::Int64;
}

bool value::is_uint64() const noexcept
{
    return kind() == kind_e::UInt64;
}

bool value::is_bool() const noexcept
{
    return kind() == kind_e::Boolean;
}

bool value::is_floating() const noexcept
{
    return kind() == kind_e::Floating;
}

std::string_view value::as_string() const
{
    return as_const_ref().as_string();
}

int64_t value::as_int64() const
{
    return as_const_ref().as_int64();
}

uint64_t value::as_uint64() const
{
    return as_const_ref().as_uint64();
}

bool value::as_bool() const
{
    return as_const_ref().as_bool();
}

double value::as_floating() const
{
    return as_const_ref().as_floating();
}

ref value::operator[](std::size_t idx)
{
    return as_ref()[idx];
}

ref value::operator[](std::string_view key)
{
    return as_ref()[key];
}

cref value::operator[](std::size_t idx) const
{
    return as_const_ref()[idx];
}

cref value::operator[](std::string_view key) const
{
    return as_const_ref()[key];
}

bool value::contains(std::string_view key) const
{
    return as_const_ref().contains(key);
}

void value::reserve(std::size_t size)
{
    return as_ref().reserve(size);
}

ref value::emplace_back(value v)
{
    return as_ref().emplace_back(std::move(v));
}

ref value::emplace_back(value_init v)
{
    return emplace_back(std::move(v.v));
}

object_iterator value::object_begin()
{
    return as_ref().object_begin();
}

object_iterator value::object_end()
{
    return as_ref().object_end();
}

array_iterator value::array_begin()
{
    return as_ref().array_begin();
}

array_iterator value::array_end()
{
    return as_ref().array_end();
}

const_object_iterator value::object_begin() const
{
    return as_const_ref().object_begin();
}

const_object_iterator value::object_end() const
{
    return as_const_ref().object_end();
}

const_array_iterator value::array_begin() const
{
    return as_const_ref().array_begin();
}

const_array_iterator value::array_end() const
{
    return as_const_ref().array_end();
}

}
