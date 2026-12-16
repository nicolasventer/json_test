cmake_minimum_required(VERSION 3.16)

project(json_test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Timer.cpp uses designated initializers. MSVC rejects them in C++17.
# The traditional preprocessor also mishandles __VA_ARGS__ in the jwrap macros.
if(MSVC)
  set(CMAKE_CXX_STANDARD 20)
  add_compile_options(/Zc:preprocessor)
endif()

include(FetchContent)

FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# Avoid mixing the CRT with MSVC on Windows.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

enable_testing()

add_library(json_test
  src/core/console/line_buffer.cpp
  src/core/console/utils/console_input.cpp
  src/core/console/console_main.cpp
  src/core/gen/console_module.cpp
  src/core/device_module_core.cpp
  src/core/utils/time.cpp
  src/core/utils/str.cpp
  libs/timer/Timer.cpp
  libs/jwrap/jwrap/yyjson/yyjson.c
)

target_include_directories(json_test
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/async_call
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/variant_map
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/timer
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/enum_ostream
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/jwrap
)

add_executable(json_test_app
  src/core/console/main.cpp
)

target_link_libraries(json_test_app
  PRIVATE
    json_test
)

add_subdirectory(src/test)
