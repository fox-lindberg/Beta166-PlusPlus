cmake_minimum_required(VERSION 3.20)
project(B166Cpp VERSION 0.1.0 LANGUAGES C CXX)

# Standard and build options shared across core, client, server, and tests.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(B166_BUILD_CLIENT "Build the SDL2/OpenGL 3.3 client executable" ON)
option(B166_BUILD_SERVER "Build the headless dedicated server executable" ON)
option(B166_BUILD_TESTS  "Build the GTest unit and differential test suite" ON)
option(B166_ASAN         "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(B166_ASAN)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CompilerWarnings)

find_package(ZLIB REQUIRED)
find_package(Threads REQUIRED)

add_subdirectory(core)

if(B166_BUILD_CLIENT)
    add_subdirectory(client)
endif()

if(B166_BUILD_SERVER)
    add_subdirectory(server)
endif()

if(B166_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
