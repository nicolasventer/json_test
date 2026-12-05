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
  src/console/line_buffer.cpp
  src/console/utils/console_input.cpp
  src/console/console_main.cpp
  src/gen/console_module.cpp
  src/device_module_core.cpp
  src/utils/time.cpp
  src/utils/str.cpp
  libs/timer/Timer.cpp
  libs/jwrap/jwrap/yyjson/yyjson.c
)

target_include_directories(json_test
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gen
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/async_call
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/variant_map
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/timer
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/enum_ostream
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/jwrap
)

# MSVC does not implement #embed. clang-cl does, and it links against the
# same CRT as the Visual Studio library build.
if(MSVC AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  find_program(JSON_TEST_CLANG_CL clang-cl REQUIRED
    HINTS "C:/Program Files/LLVM/bin")

  set(JSON_TEST_APP_OBJ "${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_CFG_INTDIR}/json_test_app_main.obj")
  set(JSON_TEST_APP_OBJ_DIR "${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_CFG_INTDIR}")

  add_custom_command(
    OUTPUT "${JSON_TEST_APP_OBJ}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${JSON_TEST_APP_OBJ_DIR}"
    COMMAND "${JSON_TEST_CLANG_CL}"
      /nologo
      /c
      /std:c++20
      /EHsc
      /GR
      /Z7
      "$<$<CONFIG:Debug>:/MDd;/Od>"
      "$<$<CONFIG:Release>:/MD;/O2>"
      "$<$<CONFIG:RelWithDebInfo>:/MD;/O2>"
      "$<$<CONFIG:MinSizeRel>:/MD;/O1>"
      /clang:-Wno-c23-extensions
      "$<LIST:TRANSFORM,$<TARGET_PROPERTY:json_test,INTERFACE_INCLUDE_DIRECTORIES>,PREPEND,/I>"
      "/Fo${JSON_TEST_APP_OBJ}"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/console/main.cpp"
    DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/src/console/main.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/console_messages.json"
    COMMAND_EXPAND_LISTS
    VERBATIM
    COMMENT "Compiling main.cpp with clang-cl"
  )

  add_executable(json_test_app "${JSON_TEST_APP_OBJ}")
  set_source_files_properties("${JSON_TEST_APP_OBJ}" PROPERTIES
    EXTERNAL_OBJECT TRUE
    GENERATED TRUE
  )
  set_target_properties(json_test_app PROPERTIES LINKER_LANGUAGE CXX)
else()
  add_executable(json_test_app
    src/console/main.cpp
  )
endif()

target_link_libraries(json_test_app
  PRIVATE
    json_test
)

add_subdirectory(tests)
