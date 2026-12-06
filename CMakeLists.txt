cmake_minimum_required(VERSION 3.20)
project(LimitOrderBook VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Shared warning settings for every target we own ----
add_library(lob_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(lob_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion)
endif()

# ---- Core library: the matching engine (no I/O, no main) ----
add_library(lob src/OrderBook.cpp)
target_include_directories(lob PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(lob PUBLIC cxx_std_20)
set_target_properties(lob PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(lob PRIVATE lob_warnings)

# ---- Demo executable that uses the library ----
add_executable(lob_app apps/main.cpp)
target_link_libraries(lob_app PRIVATE lob lob_warnings)