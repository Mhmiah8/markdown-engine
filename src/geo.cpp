#include "markdown_engine/geo.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace mde::geo {

namespace {
constexpr double kDegToRad = std::numbers::pi / 180.0;
constexpr double kKmPerDegLat = kEarthRadiusKm * kDegToRad;
}  // namespace

double haversine_km(GeoPoint a, GeoPoint b) noexcept {
    const double lat1 = a.lat * kDegToRad;
    const double lat2 = b.lat * kDegToRad;
    const double dlat = lat2 - lat1;
    const double dlon = (b.lon - a.lon) * kDegToRad;
    const double h = std::sin(dlat / 2) * std::sin(dlat / 2) +
                     std::cos(lat1) * std::cos(lat2) * std::sin(dlon / 2) * std::sin(dlon / 2);
    return 2.0 * kEarthRadiusKm * std::asin(std::min(1.0, std::sqrt(h)));
}

double lat_degrees_for_km(double km) noexcept { return km / kKmPerDegLat; }

double lat_km_between(GeoPoint a, GeoPoint b) noexcept {
    return std::abs(a.lat - b.lat) * kKmPerDegLat;
}

double lon_degrees_for_km(double km, double at_lat) noexcept {
    // Clamp so the box stays finite near the poles.
    const double cos_lat = std::max(0.01, std::cos(at_lat * kDegToRad));
    return km / (kKmPerDegLat * cos_lat);
}

Grid::Grid(double cell_size_deg) noexcept : cell_size_deg_(cell_size_deg) {}

Grid::Cell Grid::cell_of(GeoPoint p) const noexcept {
    return Cell{static_cast<std::int32_t>(std::floor(p.lat / cell_size_deg_)),
                static_cast<std::int32_t>(std::floor(p.lon / cell_size_deg_))};
}

std::uint64_t Grid::key(Cell c) noexcept {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.row)) << 32) |
           static_cast<std::uint32_t>(c.col);
}

}  // namespace mde::geo
