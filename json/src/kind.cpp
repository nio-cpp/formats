#include "nio/formats/json/kind.hpp"

#include <nio/core/unreachable.hpp>

namespace nio::formats::json
{
std::string_view to_string(kind_e k) noexcept
{
    switch (k) {
        case kind_e::Null:
            return "Null";
        case kind_e::Array:
            return "Array";
        case kind_e::Object:
            return "Object";
        case kind_e::String:
            return "String";
        case kind_e::Int64:
            return "Int64";
        case kind_e::UInt64:
            return "UInt64";
        case kind_e::Floating:
            return "Floating";
        case kind_e::Boolean:
            return "Boolean";
    }

    nio::core::unreachable();
}
}
