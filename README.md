# Markdown Engine

[![CI](https://github.com/Mhmiah8/markdown-engine/actions/workflows/ci.yml/badge.svg)](https://github.com/Mhmiah8/markdown-engine/actions/workflows/ci.yml)

Real-time matching engine that ingests supermarket markdown (price-drop) events and matches them against user subscriptions at low latency. It is the matching layer that sits alongside [RescueRail API](https://github.com/Mhmiah8/rescue-rail-api).

## Real-world use case

Reduced-price food events come in from hundreds of stores at once. Users want to know straight away when something they'd buy gets marked down nearby. This engine does that matching in real time, much like an order book matches incoming orders against resting ones, but for food.

A subscription looks like: *"chicken, under £3, at least 30% off, within 2 km of Cricklewood"*.

## How it works

```text
MarkdownEvent ──► category index ──► geo-grid cell ──► candidate subscriptions ──► exact checks ──► Alerts
                  (hash map)         (0.05° cells)      (pre-bucketed)              price, discount,
                                                                                    distance
```

- **Category index:** subscriptions are grouped by product category, so an event only sees subscriptions for what was marked down.
- **Geo grid:** London is split into 0.05° cells (about 5.5 km × 3.5 km). On insert, a subscription is placed in **every cell its radius could reach**, so matching an event looks up **one** cell instead of scanning everyone.
- **Exact checks:** each candidate is tested on price ceiling, minimum discount, then distance. A cheap north-south lower bound rejects most far-away candidates before the haversine (great-circle) calculation.
- **Slots and free list:** subscriptions live in a flat vector. Removal swaps the entry out of its buckets and recycles the slot, so add and remove stay cheap.

## Performance

Google Benchmark, Release build, synthetic Greater London workload (200 categories, 2,000 stores, radii 0.5–5 km). Measured on a shared 4 vCPU Intel Xeon @ 2.30 GHz VM with g++ 13.3, December 2026. Median of 5 repetitions:

| Active subscriptions | Time to match one event | Events / sec |
|---|---|---|
| 10,000 | ~0.26 µs | ~3.9 million |
| 100,000 | ~0.85 µs | ~1.2 million |
| 1,000,000 | ~10 µs | ~98,000 |

Loading 100,000 subscriptions takes about 88 ms (~1.1 million inserts/sec). At 1 million subscriptions each event produces about 25 alerts on average, so time there is dominated by real matches rather than lookup.

`mde_replay` runs 1 million events against 100,000 subscriptions end to end and reports p50 / p99 / p99.9 latency. On the same VM the p50 was 0.85–1.5 µs and p99 2–3.5 µs, varying with load on the shared host. Results depend on hardware, compiler and workload.

## Build, test and benchmark

Requires CMake 3.20+ and a C++20 compiler. Google Test and Google Benchmark are fetched automatically.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure     # unit tests
./build/mde_bench                              # Google Benchmark
./build/mde_replay 100000 1000000              # subscriptions, events
```

## Project structure

| Path | Purpose |
|---|---|
| `include/markdown_engine/types.hpp` | `MarkdownEvent`, `Subscription`, `Alert` |
| `include/markdown_engine/geo.hpp`, `src/geo.cpp` | Haversine distance and the lat/lon grid |
| `include/markdown_engine/matching_engine.hpp`, `src/matching_engine.cpp` | Category + grid index, add / remove / match |
| `tests/` | Google Test unit tests (matching rules, radius edges, removal, slot reuse, geo) |
| `bench/` | Google Benchmark latency benchmarks |
| `tools/replay.cpp`, `tools/workload.hpp` | Synthetic London workload and p50/p99 replay |

## Stack

- C++20, STL only in the engine
- CMake
- Google Test
- Google Benchmark
- GitHub Actions CI

## Roadmap

- Feed adapter that consumes events from RescueRail API
- Sharding by category across threads
- Per-user alert de-duplication and rate limiting
