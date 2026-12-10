# C++ Limit Order Book

[![CI](https://github.com/Dhrumit1810/cpp-limit-order-book/actions/workflows/ci.yml/badge.svg)](https://github.com/Dhrumit1810/cpp-limit-order-book/actions/workflows/ci.yml)

A limit order book and matching engine written in modern C++20, with a focus on
correctness, measurable performance, and clean engineering practice.

> **Status:** early development. The matching engine supports limit orders with
> price-time priority, partial fills and cancellation. Tests and benchmarks are next.

## Performance

Single-threaded benchmark (`benchmarks/OrderBookBench.cpp`): 1,000,000 operations
(~50% new orders, ~50% cancels, ~10% aggressive) after a 100,000-operation warm-up,
with the book held at about 7,000 resting orders.

| Machine | Throughput | Avg / op | p50 | p99 | p99.9 |
|---|---|---|---|---|---|
| MacBook Air (Apple M4), Apple Clang 17, `-O3` | 15.4 M ops/s | 65 ns | ~42 ns | ~208 ns | ~292 ns |

Latency percentiles are limited by the ~42 ns clock resolution on Apple Silicon.

To run it yourself:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel
./build-release/benchmarks/lob_bench
```

## Roadmap
- [x] Price-time priority (FIFO) matching for limit orders
- [x] Order cancellation
- [x] Unit tests and continuous integration (GitHub Actions)
- [x] Latency and throughput benchmarks
- [ ] Concurrent order ingestion via lock-free SPSC queues
- [ ] Integration with a multithreaded HTTP/SSE server for live market data

## Building

Requirements: CMake 3.20+ and a C++20 compiler (developed with Apple Clang 17).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/lob_app
```

## Project structure

```
include/lob/   Public headers of the engine library
src/           Engine implementation
apps/          Executables that use the library
```