#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "markdown_engine/geo.hpp"
#include "markdown_engine/types.hpp"

namespace mde {

// Matches incoming markdown events against standing user subscriptions.
//
// Subscriptions are indexed by category, then by geo-grid cell. A subscription
// is placed in every cell its radius could reach, so an event only has to look
// at the single cell it falls in. Candidates in that cell are then checked
// exactly: price ceiling, minimum discount and great-circle distance.
//
// Not thread-safe: use one engine per thread or shard by category.
class MatchingEngine {
public:
    explicit MatchingEngine(double cell_size_deg = 0.05);

    // Returns false if the id is already present or the subscription is invalid
    // (non-positive radius or a zero price ceiling).
    bool add_subscription(const Subscription& sub);

    // Returns false if no subscription has this id.
    bool remove_subscription(SubscriptionId id);

    // Appends one Alert per matching subscription to `out` and returns how many were added.
    std::size_t match(const MarkdownEvent& event, std::vector<Alert>& out) const;

    [[nodiscard]] std::size_t subscription_count() const noexcept { return index_.size(); }

private:
    using Bucket = std::vector<std::uint32_t>;          // slot indices
    using CellMap = std::unordered_map<std::uint64_t, Bucket>;

    struct Slot {
        Subscription sub;
        bool active = false;
    };

    geo::Grid grid_;
    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_slots_;
    std::unordered_map<SubscriptionId, std::uint32_t> index_;
    std::unordered_map<CategoryId, CellMap> by_category_;
};

}  // namespace mde
