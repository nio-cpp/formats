#pragma once

#include <concepts>
#include <type_traits>

namespace nio::formats::json
{

template <typename B>
concept is_bool = std::same_as<std::remove_cvref_t<B>, bool>;

template <typename U>
concept unsigned_integral = std::unsigned_integral<U> && !is_bool<U>;

}
