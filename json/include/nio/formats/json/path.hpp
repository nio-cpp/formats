#pragma once

#include <ranges>
#include <string>
#include <variant>
#include <vector>

#include <nio/core/meta/matcher.hpp>

#include "nio/formats/json/kind.hpp"

namespace nio::formats::json
{

/*
Path inside a JSON document: object keys and array indices.

Each path_t appends one element to a shared non-owning vector on construction and removes it
on destruction, so recursive parsing builds paths without allocations.

Path formatting (via to_string()):
- Empty path (root): "<root>"
- Top-level field: "fieldName"
- Nested fields: "field.nested.deep"
- Array elements: "items.abc[0]"
- Mixed: "users[3].addresses[0].city"
*/
struct path_t
{
    using value_type = std::vector<std::variant<std::string_view, std::size_t>>;

    path_t() = default;

    path_t(value_type& elems) noexcept
        : elems_(&elems)
    {
    }

    path_t(path_t&& rhs) noexcept
        : elems_(std::exchange(rhs.elems_, nullptr))
    {
    }

    path_t& operator=(path_t&& rhs) noexcept
    {
        reset();
        std::swap(elems_, rhs.elems_);
        return *this;
    }

    path_t operator[](std::string_view key) const
    {
        elems_->emplace_back(key);
        return path_t(*elems_);
    }

    path_t operator[](std::size_t key) const
    {
        elems_->emplace_back(key);
        return path_t(*elems_);
    }

    void reset() noexcept
    {
        if (elems_) {
            if (!elems_->empty())
                elems_->pop_back();
            elems_ = nullptr;
        }
    }

    ~path_t()
    {
        reset();
    }

    std::string to_string() const
    {
        if (elems_->empty()) {
            return "<root>";
        }
        std::string result = "";

        // clang-format off
        core::visit(elems_->front(), 
            [&](std::string_view e) { result += e; }, 
            [&](std::size_t e) { result += std::format("[{}]", e); 
        });

        for (auto& elem : *elems_ | std::ranges::views::drop(1)) {
            core::visit(elem, 
                [&](std::string_view e) { result += "."; result += e; },
                [&](std::size_t e) { result += std::format("[{}]", e);}
            );
        }

        // clang-format on

        return result;
    }

    value_type* elems_;
};

}

namespace std
{

template <>
struct formatter<nio::formats::json::path_t> : formatter<std::string_view>
{
    static auto format(const nio::formats::json::path_t& p, auto& ctx) -> decltype(ctx.out()) { return std::format_to(ctx.out(), "{}", p.to_string()); }
};

}
