# C++ Limit Order Book

[![CI](https://github.com/Dhrumit1810/cpp-limit-order-book/actions/workflows/ci.yml/badge.svg)](https://github.com/Dhrumit1810/cpp-limit-order-book/actions/workflows/ci.yml)

A limit order book and matching engine written in modern C++20, with a focus on
correctness, measurable performance, and clean engineering practice.

> **Status:** early development. The matching engine supports limit orders with
> price-time priority, partial fills and cancellation. Tests and benchmarks are next.

## Performance

On a MacBook Air (Apple Silicon), the single-threaded matching engine handles
**29.7 million operations per second, about 34 ns per operation**
(Release build, Apple clang 21).

### What is measured
- 1,000,000 operations after a 100,000-operation warm-up, generated from a fixed
  seed so every run is identical: about half new orders and half cancels, with about
  10% of all operations being aggressive orders that cross the spread and trade.
- The book holds about 7,000 resting orders, and the run produces 146,937 trades.
- Every optimisation must produce exactly the same trades. The benchmark prints a
  checksum of all of them (`d33be6d4fedc0ffc`), and CI fails if it changes.
- Throughput is the median of 5 runs. Latency is timed per operation with
  `std::chrono::steady_clock`, which ticks about every 42 ns on Apple Silicon,
  so percentiles move in steps of about 42 ns.

### Optimisation steps
Each step was measured against the version before it, with both builds run
alternately in the same session (medians of 3–4 runs).

| Change | Throughput (M ops/s) | Average (ns/op) | p99 (ns) | p99.9 (ns) | Heap allocations per 1M ops* |
|---|---|---|---|---|---|
| First version: a `std::list` per price level, `std::unordered_map` index | 15.40 | 64.9 | 208 | 292 | 1,049,499 |
| Reuse one trades vector instead of returning a new one per order | 16.05 → 16.81 (+5%) | 62.3 → 59.5 | 208 → 125 | 292 → 209 | 907,366 |
| Order pool: one vector with a free list instead of a `std::list` node per order | 17.40 → 21.26 (+22%) | 57.5 → 47.0 | 125 → 125 | 208 → 167 | 478,257 |
| Flat hash map (open addressing) instead of `std::unordered_map` | 20.92 → 29.68 (+42%) | 47.8 → 33.7 | 125 → 84 | 167 → 125 | 49,147 |

\* Counted on Linux by replacing `operator new`. The first two rows were measured
with Apple Clang 17 and the rest with Apple clang 21; the compiler change alone
moved throughput by about 1%.

### Run it yourself
```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DLOB_BUILD_TESTS=OFF
cmake --build build-release --target lob_bench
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