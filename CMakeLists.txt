cmake_minimum_required(VERSION 3.16)
project(EpiGIMP CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

include(FetchContent)

find_package(OpenGL REQUIRED)

set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.16.1
)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)

FetchContent_Declare(
    nfd
    GIT_REPOSITORY https://github.com/btzy/nativefiledialog-extended.git
    GIT_TAG        v1.4.1
)
FetchContent_MakeAvailable(nfd)

add_library(glad STATIC vendor/glad/src/gl.c)
target_include_directories(glad PUBLIC vendor/glad/include)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/vendor/imgui)
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

file(GLOB_RECURSE PROJECT_SRCS ${CMAKE_SOURCE_DIR}/project/src/*.cpp)
list(REMOVE_ITEM PROJECT_SRCS ${CMAKE_SOURCE_DIR}/project/src/main.cpp)

add_library(EpiGIMPLib STATIC ${PROJECT_SRCS})

target_include_directories(EpiGIMPLib SYSTEM PUBLIC vendor/stb)

target_include_directories(EpiGIMPLib
    PUBLIC
        project/include
        project/include/Error
        project/include/Core
        project/include/Printer
        project/include/Canvas
        project/include/Layer
        project/include/Document
        project/include/Filter
        project/include/UI
        project/include/Icon
        project/include/Tool
        project/include/Widgets
        project/include/Theme
        project/include/Palette
        project/include/History
)

target_compile_definitions(EpiGIMPLib
    PRIVATE
        EPIGIMP_ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets"
)

if(MSVC)
    target_compile_options(EpiGIMPLib PUBLIC /W4 /WX)
else()
    target_compile_options(EpiGIMPLib PUBLIC -Wall -Wextra -Werror)
endif()

target_link_libraries(EpiGIMPLib
    PUBLIC
        glfw
        glad
        imgui
        nfd
        OpenGL::GL
)

add_executable(EpiGIMP project/src/main.cpp)
target_link_libraries(EpiGIMP PRIVATE EpiGIMPLib)

file(GLOB TEST_SRCS ${CMAKE_SOURCE_DIR}/project/tests/*.cpp)
add_executable(EpiGIMPTests ${TEST_SRCS})
target_link_libraries(EpiGIMPTests PRIVATE EpiGIMPLib Catch2::Catch2WithMain)

enable_testing()
include(Catch)
catch_discover_tests(EpiGIMPTests)
