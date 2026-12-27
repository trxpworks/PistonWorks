cmake_minimum_required(VERSION 3.21)
project(PistonWorks VERSION 0.2.0 LANGUAGES C CXX)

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

set(imgui_archive "${PROJECT_SOURCE_DIR}/out/imgui-1.91.9b.zip")
if(NOT EXISTS "${imgui_archive}")
  set(imgui_archive "https://codeload.github.com/ocornut/imgui/zip/refs/tags/v1.91.9b")
endif()
FetchContent_Declare(imgui
  URL "${imgui_archive}"
  URL_HASH SHA256=fd37507c8476a6d14cc7c4b352401f31bcbd0f0d995d35390811e968c466f46e
  TLS_VERIFY ON)
FetchContent_MakeAvailable(imgui)
add_library(workbench_ui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(workbench_ui PUBLIC ${imgui_SOURCE_DIR})
target_link_libraries(workbench_ui PUBLIC glfw OpenGL::GL)

function(piston_target target)
  target_include_directories(${target} PRIVATE src)
  target_compile_features(${target} PRIVATE cxx_std_20)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /Zc:__cplusplus /utf-8)
  endif()
endfunction()

add_library(runtime STATIC src/physics/Simulation.cpp src/core/Config.cpp src/diagnostics/Performance.cpp)
target_link_libraries(runtime PRIVATE psapi)
piston_target(runtime)
set(glm_archive "${PROJECT_SOURCE_DIR}/out/glm-1.0.1.zip")
if(NOT EXISTS "${glm_archive}")
  set(glm_archive "https://codeload.github.com/g-truc/glm/zip/refs/tags/1.0.1")
endif()
FetchContent_Declare(glm
  URL "${glm_archive}"
  URL_HASH SHA256=09c5716296787e1f7fcb87b1cbdbf26814ec1288ed6259ccd30d5d9795809fa5
  SOURCE_SUBDIR glm_headers_only
  TLS_VERIFY ON)
FetchContent_MakeAvailable(glm)
add_library(geometry STATIC src/rendering/Geometry.cpp src/rendering/Assembly.cpp)
piston_target(geometry)
target_include_directories(geometry SYSTEM PUBLIC ${glm_SOURCE_DIR})
add_library(gl_loader STATIC src/rendering/glad.c)
target_include_directories(gl_loader SYSTEM PUBLIC ${glfw_SOURCE_DIR}/deps)
add_executable(PistonWorks src/main.cpp src/core/Application.cpp src/core/Window.cpp
  src/rendering/Renderer.cpp src/rendering/Scene.cpp src/ui/Workbench.cpp src/ui/Diagnostics.cpp)
piston_target(PistonWorks)
target_link_libraries(PistonWorks PRIVATE runtime workbench_ui geometry gl_loader)

enable_testing()
add_test(NAME startup COMMAND PistonWorks --version)
set_tests_properties(startup PROPERTIES PASS_REGULAR_EXPRESSION "PistonWorks")
add_test(NAME graphics COMMAND PistonWorks --probe)
set_tests_properties(graphics PROPERTIES TIMEOUT 30 LABELS gpu)
add_executable(runtime_tests tests/runtime.cpp)
piston_target(runtime_tests)
target_link_libraries(runtime_tests PRIVATE runtime)
add_test(NAME runtime COMMAND runtime_tests)
add_executable(engine_tests tests/engine.cpp)
piston_target(engine_tests)
target_link_libraries(engine_tests PRIVATE runtime)
add_test(NAME engine COMMAND engine_tests)
add_test(NAME workbench COMMAND PistonWorks --smoke)
set_tests_properties(workbench PROPERTIES TIMEOUT 45 LABELS gpu)
add_executable(control_tests tests/controls.cpp src/ui/Workbench.cpp src/ui/Diagnostics.cpp)
piston_target(control_tests)
target_link_libraries(control_tests PRIVATE runtime workbench_ui)
add_test(NAME controls COMMAND control_tests)
add_executable(geometry_tests tests/geometry.cpp)
piston_target(geometry_tests)
target_link_libraries(geometry_tests PRIVATE geometry)
add_test(NAME geometry COMMAND geometry_tests)
add_executable(performance_tests tests/performance.cpp)
piston_target(performance_tests)
target_link_libraries(performance_tests PRIVATE runtime)
add_test(NAME performance COMMAND performance_tests)
