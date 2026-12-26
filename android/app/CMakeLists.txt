# The game for Android: SDL from its source, and the game itself, which is one file as everywhere.
cmake_minimum_required(VERSION 3.22.1)
project(gridlock02 C CXX)

set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
add_subdirectory(${SDL_SOURCE} SDL3)

add_library(main SHARED ../../gridlock.cpp)
file(GLOB_RECURSE PARTS CONFIGURE_DEPENDS ../../src/*.inc ../../src/*.h ../../third_party/*.h)
set_source_files_properties(../../gridlock.cpp PROPERTIES OBJECT_DEPENDS "${PARTS}")
target_compile_features(main PRIVATE cxx_std_17)
target_compile_options(main PRIVATE -O2 -Wall)  # also in a debug build: without it the game is too slow to try
if(GL_TALK)  # -DGL_TALK=1: the driver's messages in the log
  target_compile_definitions(main PRIVATE GRIDLOCK_GL_TALK)
endif()
if(TEST_HOOK)  # -DTEST_HOOK=1: opt-in telemetry and touch input hook for automated Android tests
  target_compile_definitions(main PRIVATE GRIDLOCK_TEST_HOOK)
endif()
target_link_options(main PRIVATE -Wl,-z,max-page-size=16384)  # newer devices have pages of 16 KB
target_link_libraries(main PRIVATE SDL3::SDL3 GLESv3 log)
