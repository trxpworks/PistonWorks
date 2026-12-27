cmake_minimum_required(VERSION 3.21)
project(PistonWorks VERSION 0.1.0 LANGUAGES C CXX)

if(NOT WIN32)
  message(FATAL_ERROR "PistonWorks currently targets Windows.")
endif()

include(FetchContent)
set(GLFW_BUILD_DOCS OFF)
set(GLFW_BUILD_EXAMPLES OFF)
set(GLFW_BUILD_TESTS OFF)
set(GLFW_INSTALL OFF)
set(glfw_archive "${PROJECT_SOURCE_DIR}/out/glfw-3.4.zip")
if(NOT EXISTS "${glfw_archive}")
  set(glfw_archive "https://codeload.github.com/glfw/glfw/zip/refs/tags/3.4")
endif()
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(glfw
  URL "${glfw_archive}"
  URL_HASH SHA256=a133ddc3d3c66143eba9035621db8e0bcf34dba1ee9514a9e23e96afd39fd57a
  TLS_VERIFY ON)
FetchContent_MakeAvailable(glfw)
find_package(OpenGL REQUIRED)

add_executable(PistonWorks src/main.cpp)
target_compile_features(PistonWorks PRIVATE cxx_std_20)
target_link_libraries(PistonWorks PRIVATE glfw OpenGL::GL)
if(MSVC)
  target_compile_options(PistonWorks PRIVATE /W4 /permissive- /Zc:__cplusplus)
endif()

enable_testing()
add_test(NAME startup COMMAND PistonWorks --version)
set_tests_properties(startup PROPERTIES PASS_REGULAR_EXPRESSION "PistonWorks")
add_test(NAME graphics COMMAND PistonWorks --probe)
set_tests_properties(graphics PROPERTIES TIMEOUT 30 LABELS gpu)
