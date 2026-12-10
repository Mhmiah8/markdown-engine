#include <gtest/gtest.h>

#include "markdown_engine/geo.hpp"

using mde::GeoPoint;
using mde::geo::Grid;
using mde::geo::haversine_km;

TEST(Haversine, SamePointIsZero) {
    EXPECT_DOUBLE_EQ(0.0, haversine_km({51.5, -0.12}, {51.5, -0.12}));
}

TEST(Haversine, KnownLondonDistance) {
    // Cricklewood Broadway to King's Cross is roughly 7 km as the crow flies.
    const double d = haversine_km({51.5560, -0.2140}, {51.5308, -0.1238});
    EXPECT_NEAR(6.8, d, 0.3);
}

TEST(Haversine, IsSymmetric) {
    const GeoPoint a{51.5, -0.1};
    const GeoPoint b{51.6, 0.05};
    EXPECT_DOUBLE_EQ(haversine_km(a, b), haversine_km(b, a));
}

TEST(Grid, NegativeCoordinatesFloorCorrectly) {
    const Grid grid(0.05);
    const auto c = grid.cell_of({51.501, -0.001});
    EXPECT_EQ(1030, c.row);
    EXPECT_EQ(-1, c.col);
}

TEST(Grid, RadiusCoversCentreCell) {
    const Grid grid(0.05);
    const GeoPoint centre{51.55, -0.21};
    bool found = false;
    grid.for_each_cell_in_radius(centre, 1.0, [&](Grid::Cell c) {
        found = found || c == grid.cell_of(centre);
    });
    EXPECT_TRUE(found);
}

TEST(Grid, KeysAreDistinctForNeighbours) {
    EXPECT_NE(Grid::key({0, 1}), Grid::key({1, 0}));
    EXPECT_NE(Grid::key({-1, 0}), Grid::key({0, -1}));
}

TEST(LatKmBetween, IsALowerBoundOnHaversine) {
    const GeoPoint a{51.5560, -0.2140};
    for (const GeoPoint b : {GeoPoint{51.5308, -0.1238}, GeoPoint{51.60, -0.30}, GeoPoint{51.556, 0.10}}) {
        EXPECT_LE(mde::geo::lat_km_between(a, b), haversine_km(a, b) + 1e-9);
    }
}
