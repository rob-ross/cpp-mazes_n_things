cmake_minimum_required(VERSION 3.28)

project(mazes_n_things VERSION 0.1.0 DESCRIPTION "Portable C++23 maze experiments" LANGUAGES C CXX)

if(WIN32)
    message(FATAL_ERROR "Windows is not supported yet; use macOS or Linux.")
elseif(NOT APPLE AND NOT UNIX)
    message(FATAL_ERROR "This project currently supports only macOS and Linux.")
endif()

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# Define semantic paths to avoid confusion with CMAKE_CURRENT_SOURCE_DIR
# CMakeList.txt considers its current directory to be "CMAKE_CURRENT_SOURCE_DIR", which is confusing as there is
# normally a nested 'src' directory at this level. So we create a variable 'LIB_ROOT_DIR' to serve as the
# name of the project root directory
set(PROJ_ROOT_DIR    ${CMAKE_CURRENT_SOURCE_DIR})
set(PROJ_INCLUDE_DIR ${PROJ_ROOT_DIR}/include)
set(PROJ_SRC_DIR     ${PROJ_ROOT_DIR}/src)
set(PROJ_TEST_DIR    ${PROJ_ROOT_DIR}/test)


# Conditional compile flags
message(NOTICE "CMAKE_C_COMPILER_ID ==  ${CMAKE_C_COMPILER_ID}")
##############################################################
# GCC Debug Compile Flags
##############################################################
set( GCC_FLAGS_DEBUG "" )
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    # todo deal with the pedantic warnings in gcc which is much more strict than clang
    string(APPEND GCC_FLAGS_DEBUG "\
        -Wshadow=local \
        -Wno-error=pedantic \
        -Wno-vla-parameter \
        -Wno-nonnull-compare \
        -Wno-unknown-attributes \
    " )
    message(STATUS "set GCC_FLAGS_DEBUG to ${GCC_FLAGS_DEBUG}")
endif()

##############################################################
# CLANG Debug Compile Flags
##############################################################
set( CLANG_FLAGS_DEBUG "" )
if(CMAKE_C_COMPILER_ID MATCHES "Clang|AppleClang")
    # -Wno-unknown-warning-option
    string(APPEND CLANG_FLAGS_DEBUG "\
         -Wshadow \
         -Wno-nested-anon-types \
         -Wno-gnu-anonymous-struct \
         -Wno-gnu-include-next \
         -Wno-gnu-zero-variadic-macro-arguments \
         -Wno-unknown-attributes \
         -Wno-unused-private-field \
    " )
    message(STATUS "set CLANG_FLAGS_DEBUG to ${CLANG_FLAGS_DEBUG}")
endif()

# -fsanitize=leak doesn't work on some Mac OS.... todo investigate

if(APPLE AND CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    message(STATUS "Disabling AddressSanitizer on Apple Silicon: libasan is unavailable")
    set(SAN_FLAGS "")
elseif (APPLE)
    message(STATUS "Enabling AddressSanitizer on Apple Intel")
    set(SAN_FLAGS "-fsanitize=address")
else()
    message(STATUS "Disabling AddressSanitizer on this platform")
    set(SAN_FLAGS "")
endif()

# Helpful for debugging (CMake usually does some of this in Debug, but explicit is fine)
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} ${SAN_FLAGS} \
    -O0 -g -D_XOPEN_SOURCE_EXTENDED=1 \
    -Wall -Wpedantic -Wextra -Werror  -Wimplicit-fallthrough \
    -fno-omit-frame-pointer \
    -Wno-unused-const-variable \
    -Wno-unused-parameter \
    -Wno-unused-function \
    -Wno-unused-variable \
    -Wno-unused-but-set-variable \
    ${GCC_FLAGS_DEBUG}  \
    ${CLANG_FLAGS_DEBUG} \
")


include(cmake/ncurses.cmake)
include(cmake/roblib.cmake)

add_executable(mazes_n_things
        src/main.cpp
        src/entry_point_01.cpp
        src/ncutils.cpp
        src/view.cpp
        src/menus.cpp
        src/keys.cpp
        src/colors.cpp
        src/widget.cpp
        src/text_input.cpp
        src/events.cpp

)
target_include_directories(mazes_n_things PRIVATE ${PROJ_INCLUDE_DIR})
target_include_directories(mazes_n_things PRIVATE ${ROBLIB_INCLUDE_DIR})
target_link_libraries(mazes_n_things PRIVATE c_roblib ${NCURSES_TARGET})

include(CTest)
if(BUILD_TESTING AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_subdirectory(tests)
endif()
