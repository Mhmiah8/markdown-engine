#pragma once

#include <cstdint>

#include "markdown_engine/types.hpp"

namespace mde::geo {

inline constexpr double kEarthRadiusKm = 6371.0088;

// Great-circle distance between two points.
[[nodiscard]] double haversine_km(GeoPoint a, GeoPoint b) noexcept;

// Uniform lat/lon grid used to find nearby subscriptions without scanning them all.
class Grid {
public:
    explicit Grid(double cell_size_deg = 0.05) noexcept;

    struct Cell {
        std::int32_t row = 0;
        std::int32_t col = 0;
        friend bool operator==(Cell, Cell) = default;
    };

    [[nodiscard]] Cell cell_of(GeoPoint p) const noexcept;
    [[nodiscard]] static std::uint64_t key(Cell c) noexcept;
    [[nodiscard]] double cell_size_deg() const noexcept { return cell_size_deg_; }

    // Calls fn(Cell) for every cell that a circle of radius_km around centre could touch.
    template <typename Fn>
    void for_each_cell_in_radius(GeoPoint centre, double radius_km, Fn&& fn) const;

private:
    double cell_size_deg_;
};

[[nodiscard]] double lat_degrees_for_km(double km) noexcept;

// North-south distance only. Always <= haversine_km(a, b), so it is a safe early reject.
[[nodiscard]] double lat_km_between(GeoPoint a, GeoPoint b) noexcept;
[[nodiscard]] double lon_degrees_for_km(double km, double at_lat) noexcept;

template <typename Fn>
void Grid::for_each_cell_in_radius(GeoPoint centre, double radius_km, Fn&& fn) const {
    const double dlat = lat_degrees_for_km(radius_km);
    const double dlon = lon_degrees_for_km(radius_km, centre.lat);
    const Cell lo = cell_of({centre.lat - dlat, centre.lon - dlon});
    const Cell hi = cell_of({centre.lat + dlat, centre.lon + dlon});
    for (std::int32_t r = lo.row; r <= hi.row; ++r) {
        for (std::int32_t c = lo.col; c <= hi.col; ++c) {
            fn(Cell{r, c});
        }
    }
}

}  // namespace mde::geo
