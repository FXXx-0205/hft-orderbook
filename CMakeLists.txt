cmake_minimum_required(VERSION 3.16)
project(hft_orderbook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_library(orderbook_lib
    src/order_book.cpp
    src/matching_engine.cpp
    src/simulator.cpp
)

add_executable(orderbook_app src/main.cpp)
target_link_libraries(orderbook_app orderbook_lib)

add_executable(orderbook_benchmark benchmark/benchmark.cpp)
target_link_libraries(orderbook_benchmark orderbook_lib)

add_executable(orderbook_test_order_book tests/test_order_book.cpp)
target_link_libraries(orderbook_test_order_book orderbook_lib)

add_executable(orderbook_test_matching tests/test_matching.cpp)
target_link_libraries(orderbook_test_matching orderbook_lib)

# Optional: enable testing
enable_testing()
add_test(NAME orderbook_test_order_book COMMAND orderbook_test_order_book)
add_test(NAME orderbook_test_matching COMMAND orderbook_test_matching)
