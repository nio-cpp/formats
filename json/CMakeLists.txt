# Module json of the formats group (nio::formats::json)
#   include:   nio/formats/json.hpp, nio/formats/json/
#   namespace: nio::formats::json
# Backend: Boost.JSON. A header-only Boost has no Boost::json target: the library compiles it itself.
find_package(pfr-non-boost REQUIRED)

add_library(nio-json
    src/debug_pretty_serialize.cpp
    src/kind.cpp
    src/pretty_serlialize.cpp
    src/value.cpp
    src/ref.cpp
)
add_library(nio::formats::json ALIAS nio-json)
target_include_directories(nio-json PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
set_target_properties(nio-json PROPERTIES
    OUTPUT_NAME nio-json
    VERSION 1.0.0
    SOVERSION 1
    CXX_STANDARD 20
    CXX_EXTENSIONS OFF
    CXX_STANDARD_REQUIRED ON
)

target_sources(nio-json PRIVATE src/boost_json/ref.cpp src/boost_json/value.cpp)

find_package(Boost REQUIRED CONFIG OPTIONAL_COMPONENTS json)
if(TARGET Boost::json)
    target_link_libraries(nio-json PUBLIC Boost::json)
    set(json_deps "Boost CONFIG COMPONENTS json")
else()
    target_sources(nio-json PRIVATE src/boost_json/src.cpp)
    target_link_libraries(nio-json PUBLIC Boost::headers)
    set(json_deps "Boost CONFIG")
endif()

set_target_properties(nio-json PROPERTIES LINK_FLAGS "-Wl,--no-undefined")
target_link_libraries(nio-json PUBLIC nio::core::base pfr::pfr-non-boost)

if(NIO_ENABLE_TESTING)
    add_subdirectory(tests)
endif()

nio_group_component(formats json nio-json INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include
    DEPENDS "nio-core COMPONENTS base" pfr-non-boost ${json_deps})
