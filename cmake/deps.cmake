# The direct dependencies of this repository, their sources and versions are in nio-cpp/cmake.

nio_require(core pfr_non_boost boost)

if(NIO_ENABLE_TESTING)
    nio_require(googletest)
endif()
