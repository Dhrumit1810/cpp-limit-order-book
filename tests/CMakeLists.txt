add_executable(lob_tests OrderBookTest.cpp OrderPoolTest.cpp OrderIdMapTest.cpp BlockingQueueTest.cpp MatchingEngineTest.cpp SpscQueueTest.cpp)
target_link_libraries(lob_tests PRIVATE lob lob_warnings GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(lob_tests PROPERTIES TIMEOUT 10)