#pragma once

#include "nio/formats/json/value.hpp"

namespace nio::formats::json
{
std::string pretty_serialize(cref value,
    std::string_view indent = "  ");

// Human-readable serialization with sorted object keys, so the output is deterministic.
// Costly: use only in tests and diagnostics.
std::string debug_pretty_serialize(cref value,
    std::string_view indent = "  ");
}
