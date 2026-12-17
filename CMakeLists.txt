cmake_minimum_required(VERSION 3.25)
project(LimitOrderBook VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(LOB_BUILD_TESTS "Build the unit tests" ON)

option(LOB_BUILD_BENCHMARKS "Build the benchmarks" ON)

option(LOB_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

option(LOB_SANITIZE "Build with AddressSanitizer and UndefinedBehaviourSanitizer" OFF)

option(LOB_SANITIZE "Build with ThreadSanitizer" OFF)


if(LOB_SANITIZE AND LOB_SANITIZE_THREAD)
  message(FATAL_ERROR "LOB_SANITIZE AND LOB_SANITIZE_THREAD can't be combined : use a separate build folder for each")
endif()

if(LOB_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()




add_library(lob_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(lob_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion)
   if(LOB_WARNINGS_AS_ERRORS)
    target_compile_options(lob_warnings INTERFACE -Werror)
  endif()
endif()

find_package(Threads REQUIRED)
add_library(lob src/OrderBook.cpp src/MatchingEngine.cpp)
target_include_directories(lob PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(lob PUBLIC cxx_std_20)
set_target_properties(lob PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(lob PRIVATE lob_warnings)
target_link_libraries(lob PUBLIC Threads::Threads)

add_executable(lob_app apps/main.cpp)
target_link_libraries(lob_app PRIVATE lob lob_warnings)


if(LOB_BUILD_TESTS)
  include(FetchContent)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.17.0
    GIT_SHALLOW    TRUE
    SYSTEM
  )
  set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)   
  FetchContent_MakeAvailable(googletest)

  enable_testing()
  add_subdirectory(tests)
endif()

if(LOB_BUILD_BENCHMARKS) 
  add_subdirectory(benchmarks)
endif()
