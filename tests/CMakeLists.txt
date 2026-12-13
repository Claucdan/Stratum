set(googletest_source_dir "${PROJECT_SOURCE_DIR}/third_party/googletest")
if(NOT EXISTS "${googletest_source_dir}/CMakeLists.txt")
    message(FATAL_ERROR
        "Tests require a local GoogleTest checkout at third_party/googletest. "
        "Provide the sources there or configure with -DBUILD_TESTING=OFF.")
endif()

set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF)
add_subdirectory("${googletest_source_dir}"
                 "${CMAKE_CURRENT_BINARY_DIR}/googletest" EXCLUDE_FROM_ALL)

find_package(Threads REQUIRED)

add_executable(stratum_mutex_tests
    common/sync_primitives/mutex.cpp
    "${PROJECT_SOURCE_DIR}/include/common/timers/timer.cpp"
    "${PROJECT_SOURCE_DIR}/include/scheduler/scheduler.cpp"
)
target_link_libraries(stratum_mutex_tests PRIVATE
    stratum::stratum
    GTest::gtest_main
    Threads::Threads
)

add_executable(stratum_sleep_tests
    common/timers/sleep.cpp
    "${PROJECT_SOURCE_DIR}/include/common/timers/timer.cpp"
    "${PROJECT_SOURCE_DIR}/include/scheduler/scheduler.cpp"
)
target_link_libraries(stratum_sleep_tests PRIVATE
    stratum::stratum
    GTest::gtest_main
    Threads::Threads
)

include(GoogleTest)
gtest_discover_tests(stratum_mutex_tests PROPERTIES TIMEOUT 10)
gtest_discover_tests(stratum_sleep_tests PROPERTIES TIMEOUT 10)
