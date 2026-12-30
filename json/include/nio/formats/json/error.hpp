#pragma once

#include <nio/core/error.hpp>
#include <nio/core/meta/matcher.hpp>

#include "nio/formats/json/kind.hpp"
#include "nio/formats/json/path.hpp"

namespace nio::formats::json
{

struct error : core::error
{
    using core::error::error;
};

struct missing_field_t
{
    std::string_view field;
};

struct unexpected_kind_t
{
    kind_e got;
    kind_e expected;
};

struct validation_error_t
{
};

struct duplicate_error_t
{
};

// No reader is called then, so an error_handler does not need to accept it
struct syntax_error_t
{
};

/*
Error information captured during JSON parsing.

Bundles the error variant (missing field, type mismatch, etc.) with the path where
it occurred and the C++ type being parsed. This allows deferred error handling and
batch error reporting instead of throwing immediately.
*/
struct parse_error_info
{
    std::variant<missing_field_t, unexpected_kind_t, duplicate_error_t, validation_error_t, syntax_error_t> e;
    std::string path;
    std::string_view type;
};

/*
Concept defining the interface for custom error handlers during JSON parsing.

An error handler must accept all four error types (missing_field_t, unexpected_kind_t,
duplicate_error_t, validation_error_t) along with path and type context. This allows
users to implement custom error collection, logging, or recovery strategies.
*/
template <typename T>
concept error_handler = requires(T& t, const path_t& p, std::string_view type) {
    {
        t(p, type, missing_field_t {})
    };
    {
        t(p, type, unexpected_kind_t {})
    };
    {
        t(p, type, duplicate_error_t {})
    };
    {
        t(p, type, validation_error_t {})
    };
};

/*
Error handler that collects all parsing errors into a vector without throwing.
*/
struct collect_handler
{
    std::vector<parse_error_info>& errors;

    void operator()(const path_t& p, std::string_view type, auto&& e) const
    {
        errors.emplace_back(parse_error_info {
            .e = e,
            .path = p.to_string(),
            .type = type,
        });
    }
};

/*
Error handler that throws an exception immediately on first error.

Converts parsing errors into descriptive exceptions with full context (path, type, details).
Stops parsing at the first problem encountered. Default behavior for fail-fast scenarios.
*/
struct immediately_throw_handler
{
    void operator()(const path_t& p, std::string_view type, auto&& e) const
    {
        auto m = core::matcher {
            [&](missing_field_t e) {
                throw error("Not found field `{}` while parsing `{}`. Path: `{}`", e.field, type, p);
            },
            [&](unexpected_kind_t e) {
                throw error("Unexpected kind for `{}`. Got: `{}`, expected: `{}`, path: {}", type, e.got, e.expected, p);
            },
            [&](duplicate_error_t) {
                throw error("Duplicated elem got while parsing `{}`. Path: `{}`", type, p);
            },
            [&](validation_error_t) {
                throw error("Fail validation while parsing `{}`. Path: `{}`", type, p);
            },
            [&](syntax_error_t) {
                throw error("Syntax error while parsing `{}`", type);
            }
        };
        m(e);
    }
};

/*
Forwards errors to the underlying handler and records whether any occurred.
*/
template <typename H>
struct proxy_handler_t
{
    H&& h;
    bool has_errors = false;

    proxy_handler_t(H&& handler)
        : h(std::forward<H>(handler))
    {
    }

    void operator()(const path_t& p, std::string_view type, auto&& e)
    {
        has_errors = true;
        std::forward<H>(h)(p, type, std::forward<decltype(e)>(e));
    }
};

template <typename H>
auto proxy_handler(H&& handler)
{
    return proxy_handler_t<H>(std::forward<H>(handler));
}

static_assert(error_handler<immediately_throw_handler>);
static_assert(error_handler<collect_handler>);
static_assert(error_handler<proxy_handler_t<immediately_throw_handler>>);

}
