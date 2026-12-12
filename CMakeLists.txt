cmake_minimum_required(VERSION 3.20)

project(Stratum VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

set(SANITIZERS "" CACHE STRING "Enabled sanitizers")
if(SANITIZERS)
  add_compile_options(
    -fsanitize=${SANITIZERS}
    -fno-omit-frame-pointer
    -fno-sanitize-recover=all
    -g
  )

  add_link_options(
    -fsanitize=${SANITIZERS}
  )
endif()

add_library(stratum INTERFACE)
add_library(stratum::stratum ALIAS stratum )

target_compile_features(stratum INTERFACE cxx_std_20)
target_include_directories(stratum INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

set(stratum_spdlog_default OFF)
if("$ENV{STRATUM_ENABLE_SPDLOG}")
    set(stratum_spdlog_default ON)
endif()
option(STRATUM_ENABLE_SPDLOG "Enable spdlog support" ${stratum_spdlog_default})
target_compile_definitions(stratum INTERFACE
    STRATUM_ENABLE_SPDLOG=$<BOOL:${STRATUM_ENABLE_SPDLOG}>
)

if(STRATUM_ENABLE_SPDLOG)
    if(NOT TARGET spdlog::spdlog)
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/spdlog/CMakeLists.txt")
            message(FATAL_ERROR
                "spdlog support requires third_party/spdlog. "
                "Run git submodule update --init third_party/spdlog.")
        endif()
        add_subdirectory(third_party/spdlog EXCLUDE_FROM_ALL)
    endif()
    target_link_libraries(stratum INTERFACE spdlog::spdlog)
    target_compile_definitions(stratum INTERFACE
        $<$<CONFIG:Debug>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_TRACE>
        $<$<CONFIG:Release>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_INFO>
        $<$<CONFIG:RelWithDebInfo>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_DEBUG>
        $<$<CONFIG:MinSizeRel>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_WARN>
    )
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
