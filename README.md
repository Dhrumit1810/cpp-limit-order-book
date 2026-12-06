# C++ Limit Order Book

A limit order book and matching engine written in modern C++20, with a focus on
correctness, measurable performance, and clean engineering practice.

> **Status:** early development. The project skeleton and build system are in place;
> the matching engine is in progress.

## Roadmap
- [ ] Price-time priority (FIFO) matching for limit orders
- [ ] Order cancellation
- [ ] Unit tests and continuous integration (GitHub Actions)
- [ ] Latency and throughput benchmarks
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