cmake_minimum_required(VERSION 3.24)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_LIST_DIR)
    list(APPEND CMAKE_PROJECT_TOP_LEVEL_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/cmake/group-provider.cmake)
endif()

project(nio-formats
    DESCRIPTION "Nio data formats"
    LANGUAGES CXX
)

option(NIO_ENABLE_TESTING "Set to ON to enable building of tests" ${PROJECT_IS_TOP_LEVEL})
option(NIO_ENABLE_INSTALL "Set to ON to enable gnu install" ${PROJECT_IS_TOP_LEVEL})

if(PROJECT_IS_TOP_LEVEL)
    include(cmake/format.cmake)
endif()
include(cmake/nio-group.cmake)
enable_testing()

if(NOT COMMAND nio_group_provide)
    message(FATAL_ERROR "The function nio_group_provide() is not defined: when the group is added as a subdirectory, the dependency provider of the consumer has to define it")
endif()

find_package(nio-core REQUIRED COMPONENTS base)

# Modules of the formats family: each with its own external dependencies (json: Boost.JSON)
set(NIO_FORMATS_MODULES json)
foreach(module IN LISTS NIO_FORMATS_MODULES)
    add_subdirectory(${module})
endforeach()

nio_group_install_package(formats)

# Family aggregate when built from source: nio::formats = all built formats
add_library(nio-formats-all INTERFACE)
add_library(nio::formats ALIAS nio-formats-all)
foreach(module IN LISTS NIO_FORMATS_MODULES)
    target_link_libraries(nio-formats-all INTERFACE nio::formats::${module})
endforeach()
