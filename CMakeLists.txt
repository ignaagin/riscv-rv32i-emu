cmake_minimum_required(VERSION 3.20)
project(riscv_rv32i_emu VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

option(ENABLE_TESTS "Compile unit tests with GoogleTest" ON)
option(ENABLE_SANITIZERS "Activate AddressSanitizer and UBSan" ON)
option(ENABLE_GUI "Compile GUI w/ Dear ImGui + GLFW" ON)

add_library(project_options INTERFACE)

if(MSVC)
    target_compile_options(project_options INTERFACE /W4 /permissive-)
else()
    target_compile_options(project_options INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
    )
    if(ENABLE_SANITIZERS AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_options(project_options INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(project_options INTERFACE -fsanitize=address,undefined)
    endif()
endif()

# 1. Librería del núcleo
add_library(rv32_core STATIC
    src/cpu.cpp
    src/decoder.cpp
    src/bus.cpp
    src/ram.cpp
    src/uart.cpp
)

target_include_directories(rv32_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(rv32_core PUBLIC project_options)

# 2. Ejecutable CLI
add_executable(rv32_cli
    src/main.cpp
)

target_link_libraries(rv32_cli PRIVATE rv32_core)

# 3. Suite de tests
if(ENABLE_TESTS)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    add_subdirectory(tests)
endif()

# 4. Interfaz Gráfica (GLFW + Dear ImGui)
if(ENABLE_GUI)
    find_package(OpenGL REQUIRED)

    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glfw
        URL https://github.com/glfw/glfw/archive/refs/tags/3.4.zip
    )
    FetchContent_MakeAvailable(glfw)

    FetchContent_Declare(
        imgui
        URL https://github.com/ocornut/imgui/archive/refs/tags/v1.91.5.zip
    )
    FetchContent_GetProperties(imgui)
    if(NOT imgui_POPULATED)
        FetchContent_Populate(imgui)
    endif()

    add_library(imgui_opengl STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
    )

    target_include_directories(imgui_opengl PUBLIC
        "${imgui_SOURCE_DIR}"
        "${imgui_SOURCE_DIR}/backends"
    )

    target_link_libraries(imgui_opengl PUBLIC
        glfw
        OpenGL::GL
    )

    add_executable(rv32_gui
        src/gui_main.cpp
    )

    target_link_libraries(rv32_gui PRIVATE
        rv32_core
        imgui_opengl
    )
endif()