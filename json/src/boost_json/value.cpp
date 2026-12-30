#include "nio/formats/json/value.hpp"

#include <boost/json/object.hpp>
#include <boost/json/parse.hpp>
#include <boost/json/stream_parser.hpp>

#include "nio/formats/json/impl/boost_json.hpp"
#include "nio/formats/json/value.hpp"

namespace nio::formats::json
{

static_assert(sizeof(nio::formats::json::value) == sizeof(boost::json::value));
static_assert(alignof(nio::formats::json::value) == alignof(boost::json::value));

namespace
{

    boost::json::parse_options to_boost(parse_options_t options)
    {
        boost::json::parse_options result;
        result.max_depth = options.max_depth;
        return result;
    }

}

value::value()
{
    std::construct_at((boost::json::value*) _pimpl.data());
}

value::~value()
{
    std::destroy_at((boost::json::value*) _pimpl.data());
}

value::value(const value& j)
{
    std::construct_at((boost::json::value*) _pimpl.data(), j.as_native());
}

value::value(value&& j) noexcept
{
    std::construct_at((boost::json::value*) _pimpl.data(), std::move(j.as_native()));
}

value::value(cref v)
    : value()
{
    as_native() = v.as_native();
}

value& value::operator=(const value& j)
{
    as_native() = j.as_native();
    return *this;
}

value& value::operator=(cref j)
{
    as_native() = j.as_native();
    return *this;
}

value& value::operator=(value&& j) noexcept
{
    as_native() = std::move(j.as_native());
    return *this;
}

value value::object(std::initializer_list<std::pair<std::string_view, value_init>> list)
{
    value ret;
    ret.as_native() = boost::json::object {};

    for (auto& [key, item] : list) {
        ret[key] = item.v;
    }

    return ret;
}

value value::array(std::initializer_list<value_init> list)
{
    value ret;
    ret.as_native() = boost::json::array {};

    ret.reserve(list.size());

    for (auto& item : list) {
        ret.emplace_back(item.v);
    }

    return ret;
}

value value::null()
{
    return value {};
}

value value::string(std::string_view arg)
{
    value ret;

    boost::json::value& v = ret.as_native();
    v = arg;

    return ret;
}

value value::integer(std::int64_t arg)
{
    value ret;

    boost::json::value& v = ret.as_native();
    v = arg;

    return ret;
}

value value::uinteger(std::uint64_t arg)
{
    value ret;

    boost::json::value& v = ret.as_native();
    v = arg;

    return ret;
}

value value::boolean(bool arg)
{
    value ret;

    boost::json::value& v = ret.as_native();
    v = boost::json::value(arg); // -V601

    return ret;
}

value value::floating(double arg)
{
    value ret;

    boost::json::value& v = ret.as_native();
    v = arg;

    return ret;
}

std::optional<value> value::parse(std::string_view json, parse_options_t options)
{
    value ret;

    boost::json::value& v = ret.as_native();
    try {
        v = boost::json::parse(json, {}, to_boost(options));
    } catch (std::exception& exc) {
        return std::nullopt;
    }

    return ret;
}

std::optional<value> value::parse_prefix(std::string_view json, parse_options_t options)
{
    boost::json::stream_parser parser({}, to_boost(options));
    boost::system::error_code ec;
    // stops at the end of the first value and leaves the rest
    parser.write_some(json.data(), json.size(), ec);
    // a number is complete only at the end of the input, so `42` alone needs it
    if (!ec && !parser.done())
        parser.finish(ec);
    if (ec)
        return std::nullopt;

    value ret;
    ret.as_native() = parser.release();
    return ret;
}

}
