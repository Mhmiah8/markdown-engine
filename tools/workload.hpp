#pragma once

// Synthetic London workload shared by the replay tool and the benchmarks.

#include <cstdint>
#include <random>
#include <vector>

#include "markdown_engine/types.hpp"

namespace mde::workload {

struct Config {
    std::size_t subscriptions = 100'000;
    std::size_t events = 1'000'000;
    std::uint32_t categories = 200;
    std::uint32_t stores = 2'000;
    std::uint64_t seed = 42;
};

// Roughly Greater London.
inline constexpr double kLatMin = 51.30, kLatMax = 51.70;
inline constexpr double kLonMin = -0.50, kLonMax = 0.30;

inline std::vector<Subscription> make_subscriptions(const Config& cfg) {
    std::mt19937_64 rng(cfg.seed);
    std::uniform_real_distribution<double> lat(kLatMin, kLatMax), lon(kLonMin, kLonMax);
    std::uniform_real_distribution<double> radius(0.5, 5.0);
    std::uniform_int_distribution<std::uint32_t> category(0, cfg.categories - 1);
    std::uniform_int_distribution<std::uint32_t> max_price(100, 1'000);
    std::uniform_int_distribution<std::uint32_t> min_discount(0, 60);

    std::vector<Subscription> subs;
    subs.reserve(cfg.subscriptions);
    for (std::size_t i = 0; i < cfg.subscriptions; ++i) {
        subs.push_back(Subscription{i + 1, i % 50'000 + 1, category(rng), max_price(rng),
                                    min_discount(rng), {lat(rng), lon(rng)}, radius(rng)});
    }
    return subs;
}

inline std::vector<MarkdownEvent> make_events(const Config& cfg) {
    std::mt19937_64 rng(cfg.seed + 1);
    std::uniform_real_distribution<double> lat(kLatMin, kLatMax), lon(kLonMin, kLonMax);
    std::vector<GeoPoint> stores(cfg.stores);
    for (auto& s : stores) {
        s = {lat(rng), lon(rng)};
    }
    std::uniform_int_distribution<std::uint32_t> store(0, cfg.stores - 1);
    std::uniform_int_distribution<std::uint32_t> category(0, cfg.categories - 1);
    std::uniform_int_distribution<std::uint32_t> original(150, 1'500);
    std::uniform_int_distribution<std::uint32_t> pct_off(10, 75);

    std::vector<MarkdownEvent> events;
    events.reserve(cfg.events);
    std::int64_t ts = 1'700'000'000'000;
    for (std::size_t i = 0; i < cfg.events; ++i) {
        const std::uint32_t s = store(rng);
        const std::uint32_t was = original(rng);
        const std::uint32_t now = was - was * pct_off(rng) / 100;
        events.push_back(MarkdownEvent{i + 1, s, category(rng), now, was, stores[s], ts += 3});
    }
    return events;
}

}  // namespace mde::workload
