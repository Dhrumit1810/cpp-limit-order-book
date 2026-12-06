cmake_minimum_required(VERSION 3.20)
project(LimitOrderBook VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Core library: the matching engine (no I/O, no main) ----
add_library(lob src/OrderBook.cpp)
target_include_directories(lob PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(lob PUBLIC cxx_std_20)
set_target_properties(lob PROPERTIES CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(lob PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

# ---- Demo executable that uses the library ----
add_executable(lob_app apps/main.cpp)
target_link_libraries(lob_app PRIVATE lob)