#pragma once

// included at the bottom of json.hpp

namespace nio::formats::json
{

inline value parse_t::operator()(std::string_view json, parse_options_t options) const
{
    std::optional<value> parsed = value::parse(json, options);
    if (!parsed) {
        throw nio::formats::json::error("Syntax error got while parsing `{}`", json);
    }
    return std::move(parsed.value());
}

template <typename T>
T from_json_t<T>::operator()(cref json) const
{
    T out;

    path_t::value_type p;
    std::vector<parse_error_info> errors;
    read_from(json, out, path_t { p }, collect_handler { errors });
    if (!errors.empty()) { //-V547
        details::throw_error<T>(json, errors);
    }

    return out;
}

template <typename T>
std::optional<T> from_json_t<T>::operator()(cref json, std::vector<parse_error_info>& errors) const
{
    errors.clear();
    T out;

    path_t::value_type p;
    read_from(json, out, path_t { p }, collect_handler { errors });
    if (!errors.empty()) {
        return std::nullopt;
    }

    return out;
}

template <typename T>
T from_json_str_t<T>::operator()(std::string_view json, parse_options_t options) const
{
    T out;

    std::optional<value> v = value::parse(json, options);
    if (!v) {
        details::throw_syntax_error<T>(json);
    }
    path_t::value_type p;
    std::vector<parse_error_info> errors;
    read_from(v->as_const_ref(), out, path_t { p }, collect_handler { errors });
    if (!errors.empty()) { // -V547
        details::throw_error<T>(json, errors);
    }

    return out;
}

template <typename T>
std::optional<T> from_json_str_t<T>::operator()(
    std::string_view json, std::vector<parse_error_info>& errors, parse_options_t options) const
{
    errors.clear();
    T out;

    std::optional<value> v = value::parse(json, options);
    if (!v) {
        errors.push_back({ .e = syntax_error_t {}, .path = {}, .type = core::name_of_type_v<T> });
        return std::nullopt;
    }
    path_t::value_type p;
    read_from(v->as_const_ref(), out, path_t { p }, collect_handler { errors });

    if (!errors.empty()) { //-V547
        return std::nullopt;
    }

    return out;
}

template <typename T>
value to_json_t::operator()(const T& t) const
{
    value json;
    write_to(json, t);
    return json;
}

template <typename T>
std::string to_json_str_t::operator()(const T& t) const
{
    value json;
    write_to(json, t);
    return json.serialize();
}

template <typename T>
std::string to_pretty_json_t::operator()(const T& t) const
{
    value json;
    write_to(json, t);
    return json.pretty_serialize();
}

template <typename T>
std::string to_debug_pretty_json_t::operator()(const T& t) const
{
    value json;
    write_to(json, t);
    return json.debug_pretty_serialize();
}

} // namespace nio::formats::json
