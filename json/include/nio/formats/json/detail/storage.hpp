#pragma once

#include <cstdint>

#include "nio/formats/json/consts.hpp"

namespace nio::formats::json::details
{

/* Inline storage of json::value: the type with the layout of the backend value, so that the size and the alignment
 * follow the platform (pointer width, alignment of 64-bit members). The backend sources static_assert that they match
 * the real backend type. */
// boost::json::value: storage_ptr and the scalar (kind and a 64-bit number)
struct value_storage
{
    void* storage;
    unsigned char kind;
    union
    {
        std::int64_t integer;
        double real;
    } scalar;
};

}
