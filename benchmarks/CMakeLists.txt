add_executable(lob_bench OrderBookBench.cpp)
target_link_libraries(lob_bench PRIVATE lob lob_warnings)

add_executable(lob_queue_bench QueueBench.cpp)
target_link_libraries(lob_queue_bench PRIVATE lob lob_warnings)
