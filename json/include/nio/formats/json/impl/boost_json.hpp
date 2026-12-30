#include "boost/json/value.hpp"
#include "nio/formats/json/ref.hpp"
#include "nio/formats/json/value.hpp"

namespace nio::formats::json
{

inline auto& value::as_native()
{
    return *(boost::json::value*) _pimpl.data();
}

inline const auto& value::as_native() const
{
    return *(boost::json::value*) _pimpl.data();
}

inline auto& ref::as_native() const
{
    return *(boost::json::value*) _pimpl;
}

inline const auto& cref::as_native() const
{
    return *(const boost::json::value*) _pimpl;
}

}
