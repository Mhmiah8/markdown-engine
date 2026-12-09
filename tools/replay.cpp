// Replays a synthetic London workload through the engine and reports
// throughput plus p50 / p99 / p99.9 per-event matching latency.
//
// Usage: mde_replay [subscriptions] [events]

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

#include "markdown_engine/matching_engine.hpp"
#include "workload.hpp"

int main(int argc, char** argv) {
    mde::workload::Config cfg;
    if (argc > 1) cfg.subscriptions = std::strtoull(argv[1], nullptr, 10);
    if (argc > 2) cfg.events = std::strtoull(argv[2], nullptr, 10);

    const auto subs = mde::workload::make_subscriptions(cfg);
    const auto events = mde::workload::make_events(cfg);

    mde::MatchingEngine engine;
    const auto load_start = std::chrono::steady_clock::now();
    for (const auto& s : subs) engine.add_subscription(s);
    const auto load_end = std::chrono::steady_clock::now();

    std::vector<mde::Alert> alerts;
    alerts.reserve(1024);
    std::vector<std::uint32_t> latencies_ns;
    latencies_ns.reserve(events.size());
    std::size_t total_alerts = 0;

    const auto run_start = std::chrono::steady_clock::now();
    for (const auto& e : events) {
        const auto t0 = std::chrono::steady_clock::now();
        alerts.clear();
        total_alerts += engine.match(e, alerts);
        const auto t1 = std::chrono::steady_clock::now();
        latencies_ns.push_back(static_cast<std::uint32_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count()));
    }
    const auto run_end = std::chrono::steady_clock::now();

    std::sort(latencies_ns.begin(), latencies_ns.end());
    auto pct = [&](double p) {
        return latencies_ns[static_cast<std::size_t>(p * static_cast<double>(latencies_ns.size() - 1))];
    };
    const double load_ms = std::chrono::duration<double, std::milli>(load_end - load_start).count();
    const double run_s = std::chrono::duration<double>(run_end - run_start).count();

    std::cout << std::fixed << std::setprecision(2)
              << "Subscriptions loaded: " << engine.subscription_count() << " in " << load_ms << " ms\n"
              << "Events processed:     " << events.size() << " in " << run_s * 1000.0 << " ms\n"
              << "Alerts emitted:       " << total_alerts << "\n"
              << "Throughput:           " << static_cast<double>(events.size()) / run_s / 1e6
              << " M events/sec\n"
              << "Latency p50 / p99 / p99.9: " << pct(0.50) << " / " << pct(0.99) << " / "
              << pct(0.999) << " ns\n";
    return 0;
}
