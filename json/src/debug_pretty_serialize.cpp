#include <map>

#include "nio/formats/json/pretty_serialize.hpp"

namespace nio::formats::json
{
namespace
{
    void append_indent(std::string& result, std::string_view indent, int quantity)
    {
        result.reserve(indent.size() + quantity);
        for (int i = 0; i < quantity; i++) {
            result.append(indent);
        }
    }

    std::string serialize_value_debug(cref jv, std::string_view indent,
        int quantity);

    std::string serialize_object_debug(cref obj, std::string_view indent,
        int quantity)
    {
        if (obj.object_size() == 0)
            return "{}";

        std::map<std::string_view, cref> sorted_keys;
        for (auto [key, v] : obj.as_object()) {
            sorted_keys.emplace(key, v);
        }

        std::string result = "{\n";
        for (auto it = sorted_keys.begin(); it != sorted_keys.end(); it++) {
            append_indent(result, indent, quantity + 1);
            result += value::string(it->first).serialize() + " : "
                + serialize_value_debug(it->second, indent, quantity + 1);
            if (std::next(it) != sorted_keys.end())
                result += ",\n";
        }
        result += "\n";
        append_indent(result, indent, quantity);
        result += "}";
        return result;
    }

    std::string serialize_array_debug(cref arr, std::string_view indent,
        int quantity)
    {
        if (arr.array_size() == 0)
            return "[]";

        std::string result = "[\n";
        for (auto it = arr.array_begin(); it != arr.array_end(); ++it) {
            append_indent(result, indent, quantity + 1);
            result += serialize_value_debug(*it, indent, quantity + 1);
            if (std::next(it) != arr.array_end())
                result += ",\n";
        }
        result += "\n";
        append_indent(result, indent, quantity);
        result += "]";
        return result;
    }

    std::string serialize_value_debug(cref jv, std::string_view indent,
        int quantity)
    {
        switch (jv.kind()) {
            case kind_e::Object:
                return serialize_object_debug(jv, indent, quantity);
            case kind_e::Array:
                return serialize_array_debug(jv, indent, quantity);
            case kind_e::String:
                return jv.serialize();
            case kind_e::UInt64:
            case kind_e::Int64:
            case kind_e::Floating:
                return jv.serialize();
            case kind_e::Boolean:
                return jv.as_bool() ? "true" : "false";
            case kind_e::Null:
                return "null";
        }
        return "";
    }
} // namespace

std::string debug_pretty_serialize(cref value,
    std::string_view indent)
{
    return serialize_value_debug(value, indent, 0);
}

} // namespace nio::formats::json
