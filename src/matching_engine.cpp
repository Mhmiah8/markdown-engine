#include "markdown_engine/matching_engine.hpp"

#include <algorithm>

namespace mde {

MatchingEngine::MatchingEngine(double cell_size_deg) : grid_(cell_size_deg) {}

bool MatchingEngine::add_subscription(const Subscription& sub) {
    if (sub.radius_km <= 0.0 || sub.max_price_pence == 0 || index_.contains(sub.id)) {
        return false;
    }

    std::uint32_t slot;
    if (!free_slots_.empty()) {
        slot = free_slots_.back();
        free_slots_.pop_back();
        slots_[slot] = Slot{sub, true};
    } else {
        slot = static_cast<std::uint32_t>(slots_.size());
        slots_.push_back(Slot{sub, true});
    }
    index_.emplace(sub.id, slot);

    CellMap& cells = by_category_[sub.category_id];
    grid_.for_each_cell_in_radius(sub.location, sub.radius_km, [&](geo::Grid::Cell c) {
        cells[geo::Grid::key(c)].push_back(slot);
    });
    return true;
}

bool MatchingEngine::remove_subscription(SubscriptionId id) {
    const auto it = index_.find(id);
    if (it == index_.end()) {
        return false;
    }
    const std::uint32_t slot = it->second;
    const Subscription& sub = slots_[slot].sub;

    const auto cat_it = by_category_.find(sub.category_id);
    if (cat_it != by_category_.end()) {
        CellMap& cells = cat_it->second;
        grid_.for_each_cell_in_radius(sub.location, sub.radius_km, [&](geo::Grid::Cell c) {
            const auto cell_it = cells.find(geo::Grid::key(c));
            if (cell_it == cells.end()) {
                return;
            }
            Bucket& bucket = cell_it->second;
            const auto pos = std::find(bucket.begin(), bucket.end(), slot);
            if (pos != bucket.end()) {
                *pos = bucket.back();  // order within a bucket does not matter
                bucket.pop_back();
            }
            if (bucket.empty()) {
                cells.erase(cell_it);
            }
        });
        if (cells.empty()) {
            by_category_.erase(cat_it);
        }
    }

    slots_[slot].active = false;
    free_slots_.push_back(slot);
    index_.erase(it);
    return true;
}

std::size_t MatchingEngine::match(const MarkdownEvent& event, std::vector<Alert>& out) const {
    const auto cat_it = by_category_.find(event.category_id);
    if (cat_it == by_category_.end()) {
        return 0;
    }
    const auto cell_it = cat_it->second.find(geo::Grid::key(grid_.cell_of(event.location)));
    if (cell_it == cat_it->second.end()) {
        return 0;
    }

    const std::uint32_t discount = event.discount_percent();
    std::size_t added = 0;
    for (const std::uint32_t slot : cell_it->second) {
        const Slot& s = slots_[slot];
        if (!s.active || event.price_pence > s.sub.max_price_pence ||
            discount < s.sub.min_discount_percent) {
            continue;
        }
        // Cheap lower bound first: great-circle distance is never less than the
        // north-south distance, so most out-of-range candidates skip the trig.
        if (geo::lat_km_between(event.location, s.sub.location) > s.sub.radius_km) {
            continue;
        }
        const double distance = geo::haversine_km(event.location, s.sub.location);
        if (distance > s.sub.radius_km) {
            continue;
        }
        out.push_back(Alert{s.sub.id, s.sub.user_id, event.id, distance});
        ++added;
    }
    return added;
}

}  // namespace mde
