cmake_minimum_required(VERSION 3.10)
project(LimitOrderBook VERSION 1.0)

# Specify C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Add thread support for lock-free queues
find_package(Threads REQUIRED)

# Include directories (we will create this folder next)
include_directories(include)

# Add the main executable (commented out until we write the C++ files)
# add_executable(order_book src/main.cpp src/OrderBook.cpp)
# target_link_libraries(order_book Threads::Threads)