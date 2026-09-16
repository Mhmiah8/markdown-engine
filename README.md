# Markdown Engine

Real-time matching engine that ingests supermarket markdown events and matches them against user subscriptions at low latency.

## Real-world use case

Reduced-price food events come in from hundreds of stores at once. Users want to know instantly when something they'd buy gets marked down nearby. This engine does that matching in real time — the same way an order book matches trades against resting orders, but for food.

## Stack

- C++20
- CMake
- Google Test (unit tests)
- Google Benchmark (latency benchmarks)
- Linux

## Status

🚧 In development — data structures and matching logic being built.

## How it works

- Each store has an item book (like an order book)
- Each user has subscriptions (like resting orders)
- New markdown event → match against eligible subscriptions → emit alert
- Benchmarked for events/sec and p50/p99 latency
