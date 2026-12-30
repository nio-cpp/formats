#include "nio/formats/json/ref.hpp"

#include "nio/formats/json/pretty_serialize.hpp"
#include "nio/formats/json/value.hpp"

namespace nio::formats::json
{

namespace
{
    ref unconst(cref v)
    {
        return ref(v._pimpl);
    }
}

cref::cref(const value& r)
    : _pimpl((void*) r._pimpl.data())
{
}

cref::cref(const ref& r)
    : _pimpl(r._pimpl)
{
}

kind_e ref::kind() const noexcept
{
    return as_const().kind();
}

const ref& ref::operator=(std::nullopt_t) const&
{
    return *this = value::null();
}

const ref& ref::operator=(std::int64_t i) const&
{
    return *this = value::integer(i);
}

const ref& ref::operator=(std::uint64_t u) const&
{
    return *this = value::uinteger(u);
}

const ref& ref::operator=(std::string_view s) const&
{
    return *this = value::string(s);
}

void ref::store(bool b) const
{
    *this = value::boolean(b);
}

const ref& ref::operator=(double d) const&
{
    return *this = value::floating(d);
}

cref ref::as_const() const noexcept
{
    return cref(_pimpl);
}

bool cref::is_object() const noexcept
{
    return kind() == kind_e::Object;
}

bool cref::is_array() const noexcept
{
    return kind() == kind_e::Array;
}

bool cref::is_null() const noexcept
{
    return kind() == kind_e::Null;
}

bool cref::is_string() const noexcept
{
    return kind() == kind_e::String;
}

bool cref::is_int64() const noexcept
{
    return kind() == kind_e::Int64;
}

bool cref::is_uint64() const noexcept
{
    return kind() == kind_e::UInt64;
}

bool cref::is_bool() const noexcept
{
    return kind() == kind_e::Boolean;
}

bool cref::is_floating() const noexcept
{
    return kind() == kind_e::Floating;
}

bool ref::is_object() const noexcept
{
    return as_const().is_object();
}

bool ref::is_array() const noexcept
{
    return as_const().is_array();
}

bool ref::is_null() const noexcept
{
    return as_const().is_null();
}

bool ref::is_string() const noexcept
{
    return as_const().is_string();
}

bool ref::is_int64() const noexcept
{
    return as_const().is_int64();
}
bool ref::is_uint64() const noexcept
{
    return as_const().is_uint64();
}

bool ref::is_bool() const noexcept
{
    return as_const().is_bool();
}

bool ref::is_floating() const noexcept
{
    return as_const().is_floating();
}

std::string_view ref::as_string() const
{
    return as_const().as_string();
}

std::int64_t ref::as_int64() const
{
    return as_const().as_int64();
}

std::uint64_t ref::as_uint64() const
{
    return as_const().as_uint64();
}

bool ref::as_bool() const
{
    return as_const().as_bool();
}

double ref::as_floating() const
{
    return as_const().as_floating();
}

ref ref::operator[](std::size_t idx) const
{
    return unconst(as_const()[idx]);
}

std::size_t ref::object_size() const
{
    return as_const().object_size();
}

std::size_t ref::array_size() const
{
    return as_const().array_size();
}

bool ref::contains(std::string_view key) const
{
    return as_const().contains(key);
}

std::string cref::pretty_serialize(std::string_view indent) const
{
    return nio::formats::json::pretty_serialize(*this, indent);
}

std::string cref::debug_pretty_serialize(std::string_view indent) const
{
    return nio::formats::json::debug_pretty_serialize(*this, indent);
}

std::string ref::serialize() const
{
    return as_const().serialize();
}

std::string ref::pretty_serialize(std::string_view indent) const
{
    return as_const().pretty_serialize(indent);
}

std::string ref::debug_pretty_serialize(std::string_view indent) const
{
    return as_const().debug_pretty_serialize(indent);
}

ref ref::emplace_back(value_init v) const
{
    return emplace_back(std::move(v.v));
}

}
