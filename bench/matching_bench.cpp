#include <benchmark/benchmark.h>

#include <vector>

#include "../tools/workload.hpp"
#include "markdown_engine/matching_engine.hpp"

namespace {

void BM_MatchEvent(benchmark::State& state) {
    mde::workload::Config cfg;
    cfg.subscriptions = static_cast<std::size_t>(state.range(0));
    cfg.events = 100'000;
    const auto subs = mde::workload::make_subscriptions(cfg);
    const auto events = mde::workload::make_events(cfg);

    mde::MatchingEngine engine;
    for (const auto& s : subs) engine.add_subscription(s);

    std::vector<mde::Alert> alerts;
    alerts.reserve(1024);
    std::size_t i = 0;
    for (auto _ : state) {
        alerts.clear();
        benchmark::DoNotOptimize(engine.match(events[i], alerts));
        i = (i + 1) % events.size();
    }
    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations()));
}
BENCHMARK(BM_MatchEvent)->Arg(10'000)->Arg(100'000)->Arg(1'000'000);

void BM_AddSubscription(benchmark::State& state) {
    mde::workload::Config cfg;
    cfg.subscriptions = 100'000;
    const auto subs = mde::workload::make_subscriptions(cfg);
    for (auto _ : state) {
        mde::MatchingEngine engine;
        for (const auto& s : subs) engine.add_subscription(s);
        benchmark::DoNotOptimize(engine.subscription_count());
    }
    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations() * subs.size()));
}
BENCHMARK(BM_AddSubscription)->Unit(benchmark::kMillisecond);

}  // namespace

BENCHMARK_MAIN();
