#pragma once

#include <cstdint>

namespace mde {

using EventId = std::uint64_t;
using SubscriptionId = std::uint64_t;
using UserId = std::uint64_t;
using StoreId = std::uint32_t;
using CategoryId = std::uint32_t;

struct GeoPoint {
    double lat = 0.0;
    double lon = 0.0;
};

// A price drop on one item in one store ("chicken breast now £2.10, was £4.20").
struct MarkdownEvent {
    EventId id = 0;
    StoreId store_id = 0;
    CategoryId category_id = 0;
    std::uint32_t price_pence = 0;
    std::uint32_t original_price_pence = 0;
    GeoPoint location;
    std::int64_t timestamp_ms = 0;

    // Whole-percent discount, rounded down. 0 if the original price is unknown or not higher.
    [[nodiscard]] std::uint32_t discount_percent() const noexcept {
        if (original_price_pence == 0 || price_pence >= original_price_pence) {
            return 0;
        }
        const auto saved = static_cast<std::uint64_t>(original_price_pence - price_pence);
        return static_cast<std::uint32_t>(saved * 100 / original_price_pence);
    }
};

// A user's standing alert ("chicken under £3 within 2 km of home, at least 30% off").
struct Subscription {
    SubscriptionId id = 0;
    UserId user_id = 0;
    CategoryId category_id = 0;
    std::uint32_t max_price_pence = 0;
    std::uint32_t min_discount_percent = 0;
    GeoPoint location;
    double radius_km = 0.0;
};

struct Alert {
    SubscriptionId subscription_id = 0;
    UserId user_id = 0;
    EventId event_id = 0;
    double distance_km = 0.0;
};

}  // namespace mde
