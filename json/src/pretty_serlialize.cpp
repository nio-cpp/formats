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

    std::string serialize_value(cref jv, std::string_view indent,
        int quantity);

    std::string serialize_object(cref obj, std::string_view indent,
        int quantity)
    {
        if (obj.object_size() == 0)
            return "{}";

        std::string result = "{\n";
        for (auto it = obj.object_begin(); it != obj.object_end(); ++it) {
            append_indent(result, indent, quantity + 1);
            auto [key, value] = *it;
            result += value::string(key).serialize() + " : " + serialize_value(value, indent, quantity + 1);
            if (std::next(it) != obj.object_end())
                result += ",\n";
        }
        result += "\n";
        append_indent(result, indent, quantity);
        result += "}";
        return result;
    }

    std::string serialize_array(cref arr, std::string_view indent,
        int quantity)
    {
        if (arr.array_size() == 0)
            return "[]";

        std::string result = "[\n";
        for (auto it = arr.array_begin(); it != arr.array_end(); ++it) {
            append_indent(result, indent, quantity + 1);
            result += serialize_value(*it, indent, quantity + 1);
            if (std::next(it) != arr.array_end())
                result += ",\n";
        }
        result += "\n";
        append_indent(result, indent, quantity);
        result += "]";
        return result;
    }

    std::string serialize_value(cref jv, std::string_view indent,
        int quantity)
    {
        switch (jv.kind()) {
            case kind_e::Object:
                return serialize_object(jv, indent, quantity);
            case kind_e::Array:
                return serialize_array(jv, indent, quantity);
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

std::string pretty_serialize(cref value, std::string_view indent)
{
    return serialize_value(value, indent, 0);
}

}
