#include <gtest/gtest.h>

#include <vector>

#include "markdown_engine/matching_engine.hpp"

using namespace mde;

namespace {

constexpr GeoPoint kCricklewood{51.5560, -0.2140};
constexpr GeoPoint kKilburn{51.5470, -0.1910};      // ~1.8 km from Cricklewood
constexpr GeoPoint kKingsCross{51.5308, -0.1238};   // ~6.8 km from Cricklewood
constexpr CategoryId kChicken = 1;
constexpr CategoryId kBread = 2;

Subscription chicken_sub(SubscriptionId id, GeoPoint where = kCricklewood, double radius_km = 2.0,
                         std::uint32_t max_price = 300, std::uint32_t min_discount = 0) {
    return Subscription{id, 100 + id, kChicken, max_price, min_discount, where, radius_km};
}

MarkdownEvent chicken_event(EventId id, GeoPoint where, std::uint32_t price = 250,
                            std::uint32_t original = 500) {
    return MarkdownEvent{id, 7, kChicken, price, original, where, 0};
}

}  // namespace

TEST(MatchingEngine, MatchesNearbyCheapEnoughEvent) {
    MatchingEngine engine;
    ASSERT_TRUE(engine.add_subscription(chicken_sub(1)));

    std::vector<Alert> alerts;
    EXPECT_EQ(1u, engine.match(chicken_event(10, kKilburn), alerts));
    ASSERT_EQ(1u, alerts.size());
    EXPECT_EQ(1u, alerts[0].subscription_id);
    EXPECT_EQ(101u, alerts[0].user_id);
    EXPECT_EQ(10u, alerts[0].event_id);
    EXPECT_NEAR(1.8, alerts[0].distance_km, 0.2);
}

TEST(MatchingEngine, IgnoresEventsOutsideRadius) {
    MatchingEngine engine;
    engine.add_subscription(chicken_sub(1));
    std::vector<Alert> alerts;
    EXPECT_EQ(0u, engine.match(chicken_event(10, kKingsCross), alerts));
}

TEST(MatchingEngine, LargerRadiusReachesFurtherEvents) {
    MatchingEngine engine;
    engine.add_subscription(chicken_sub(1, kCricklewood, 8.0));
    std::vector<Alert> alerts;
    EXPECT_EQ(1u, engine.match(chicken_event(10, kKingsCross), alerts));
}

TEST(MatchingEngine, RespectsPriceCeilingInclusive) {
    MatchingEngine engine;
    engine.add_subscription(chicken_sub(1, kCricklewood, 2.0, 300));
    std::vector<Alert> alerts;
    EXPECT_EQ(1u, engine.match(chicken_event(10, kKilburn, 300), alerts));
    EXPECT_EQ(0u, engine.match(chicken_event(11, kKilburn, 301), alerts));
}

TEST(MatchingEngine, RespectsMinimumDiscount) {
    MatchingEngine engine;
    engine.add_subscription(chicken_sub(1, kCricklewood, 2.0, 300, 50));
    std::vector<Alert> alerts;
    EXPECT_EQ(0u, engine.match(chicken_event(10, kKilburn, 250, 400), alerts));  // 37% off
    EXPECT_EQ(1u, engine.match(chicken_event(11, kKilburn, 200, 400), alerts));  // 50% off
}

TEST(MatchingEngine, OnlyMatchesSameCategory) {
    MatchingEngine engine;
    engine.add_subscription(chicken_sub(1));
    MarkdownEvent bread = chicken_event(10, kKilburn);
    bread.category_id = kBread;
    std::vector<Alert> alerts;
    EXPECT_EQ(0u, engine.match(bread, alerts));
}

TEST(MatchingEngine, MatchesEverySubscriberOnce) {
    MatchingEngine engine;
    for (SubscriptionId id = 1; id <= 50; ++id) {
        engine.add_subscription(chicken_sub(id, kCricklewood, 3.0));
    }
    std::vector<Alert> alerts;
    EXPECT_EQ(50u, engine.match(chicken_event(10, kKilburn), alerts));
}

TEST(MatchingEngine, RejectsDuplicateAndInvalidSubscriptions) {
    MatchingEngine engine;
    EXPECT_TRUE(engine.add_subscription(chicken_sub(1)));
    EXPECT_FALSE(engine.add_subscription(chicken_sub(1)));
    EXPECT_FALSE(engine.add_subscription(chicken_sub(2, kCricklewood, 0.0)));
    EXPECT_FALSE(engine.add_subscription(chicken_sub(3, kCricklewood, 2.0, 0)));
    EXPECT_EQ(1u, engine.subscription_count());
}

TEST(MatchingEngine, RemovedSubscriptionStopsMatching) {
    MatchingEngine engine;
    engine.add_subscription(chicken_sub(1));
    engine.add_subscription(chicken_sub(2));
    EXPECT_TRUE(engine.remove_subscription(1));
    EXPECT_FALSE(engine.remove_subscription(1));

    std::vector<Alert> alerts;
    EXPECT_EQ(1u, engine.match(chicken_event(10, kKilburn), alerts));
    EXPECT_EQ(2u, alerts[0].subscription_id);
    EXPECT_EQ(1u, engine.subscription_count());
}

TEST(MatchingEngine, ReusesSlotsAfterRemoval) {
    MatchingEngine engine;
    engine.add_subscription(chicken_sub(1));
    engine.remove_subscription(1);
    engine.add_subscription(chicken_sub(2, kKingsCross, 1.0));

    std::vector<Alert> alerts;
    EXPECT_EQ(0u, engine.match(chicken_event(10, kKilburn), alerts));
    EXPECT_EQ(1u, engine.match(chicken_event(11, kKingsCross), alerts));
    EXPECT_EQ(2u, alerts[0].subscription_id);
}

TEST(MatchingEngine, EventWithNoKnownOriginalPriceHasZeroDiscount) {
    const MarkdownEvent e = chicken_event(1, kKilburn, 250, 0);
    EXPECT_EQ(0u, e.discount_percent());
}
