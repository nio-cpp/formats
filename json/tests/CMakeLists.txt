find_package(GTest REQUIRED)

include(GoogleTest)

add_executable(nio-json-tests
    basic.cpp
    assignment.cpp
    complex_aggregate.cpp
    simple_aggregate.cpp
    debug_pretty_serialize.cpp
    detail_errors.cpp
    oneof.cpp
    pipes.cpp
    required_optional.cpp
    scoped_enum.cpp
)
target_link_libraries(nio-json-tests PUBLIC
    nio-json
    GTest::gtest
    GTest::gtest_main
)
set_target_properties(nio-json-tests PROPERTIES CXX_STANDARD 20 CXX_EXTENSIONS OFF CXX_STANDARD_REQUIRED ON)

add_test(NAME nio-json-tests COMMAND nio-json-tests)
