# C++ Limit Order Book

A high-performance, multithreaded Limit Order Book (LOB) engine written in C++. 
Designed for O(1) order execution and cancellation using optimized data structures.

## Core Architecture
* **Matching Engine:** Price-Time Priority (FIFO) execution.
* **Concurrency:** Lock-free ring buffer for concurrent order ingestion by worker threads.
* **Integration:** HTTP server with Server-Sent Events (SSE) for real-time market data broadcasting.