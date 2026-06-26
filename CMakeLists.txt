cmake_minimum_required(VERSION 3.20)
project(glog CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -fno-omit-frame-pointer -g")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address")
endif()

find_package(Curses REQUIRED)
# Prefer ncursesw for correct UTF-8 / wide-character rendering.
find_library(NCURSESW_LIB NAMES ncursesw)
if(NCURSESW_LIB)
    set(CURSES_LIBRARIES ${NCURSESW_LIB})
endif()

include(FetchContent)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.15.0
    GIT_SHALLOW    TRUE
)
set(SPDLOG_BUILD_SHARED  OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS   OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(spdlog)

add_executable(glog
    src/main.cpp
    src/app.cpp
    src/git.cpp
    src/util.cpp
    src/ui/ui.cpp
    src/ui/log_pane.cpp
    src/ui/diff_pane.cpp
    src/ui/status_bar.cpp
)
target_include_directories(glog PRIVATE include ${CURSES_INCLUDE_DIR})
target_link_libraries(glog PRIVATE ${CURSES_LIBRARIES} spdlog::spdlog)
target_compile_options(glog PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O3 -march=native>
)

enable_testing()
add_subdirectory(tests)
