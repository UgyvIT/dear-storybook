#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/random.h"

#include "fixed_point.h"
#include "support/image_matchers.h"
#include "triangle_setup.h"

namespace dsb::render {
namespace {

FixedPoint Pixels(float x, float y) {
  return ToFixed(x, y);
}

TriangleSetup Prepare(FixedPoint a, FixedPoint b, FixedPoint c) {
  const std::optional<TriangleSetup> setup = SetupTriangle({a, b, c});
  EXPECT_TRUE(setup.has_value());
  return setup.value_or(TriangleSetup{});
}

bool Covers(const TriangleSetup& setup, int px, int py) {
  return std::ranges::all_of(
      setup.edges, [&](const EdgeFunction& edge) { return edge.Covers(edge.At(px, py)); });
}

// Counts how often each pixel centre of an area is covered by the triangles added to it.
class CoverageGrid {
 public:
  CoverageGrid(int width, int height)
      : width_(width),
        height_(height),
        counts_(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 0) {}

  void Add(const TriangleSetup& setup) {
    for (int py = 0; py < height_; ++py) {
      for (int px = 0; px < width_; ++px) {
        if (Covers(setup, px, py)) {
          ++counts_[Index(px, py)];
        }
      }
    }
  }

  [[nodiscard]] const std::vector<int>& Counts() const { return counts_; }

  /// Describes the first pixel not covered exactly once inside `inside` or not uncovered outside
  /// it; empty when every pixel is as expected.
  [[nodiscard]] std::string FirstMismatch(const Rect& inside) const {
    for (int py = 0; py < height_; ++py) {
      for (int px = 0; px < width_; ++px) {
        const int expected = inside.Contains(px, py) ? 1 : 0;
        if (counts_[Index(px, py)] != expected) {
          return std::format("pixel ({}, {}) covered {} times, expected {}", px, py,
                             counts_[Index(px, py)], expected);
        }
      }
    }
    return {};
  }

 private:
  [[nodiscard]] std::size_t Index(int px, int py) const {
    return (static_cast<std::size_t>(py) * static_cast<std::size_t>(width_))
           + static_cast<std::size_t>(px);
  }

  int width_;
  int height_;
  std::vector<int> counts_;
};

TEST(ToFixed, RoundsToTheNearestSubpixel) {
  EXPECT_EQ(ToFixed(0.0F), 0);
  EXPECT_EQ(ToFixed(1.0F), 256);
  EXPECT_EQ(ToFixed(0.5F), 128);
  EXPECT_EQ(ToFixed(-2.25F), -576);
  EXPECT_EQ(ToFixed(1.0F / 512.0F), 1);   // exactly half a subpixel rounds up
  EXPECT_EQ(ToFixed(-1.0F / 512.0F), 0);  // ... also when negative
  EXPECT_EQ(ToFixed(-3.0F / 512.0F), -1);
  EXPECT_EQ(ToFixed(0.0019F), 0);  // just below half a subpixel
}

TEST(ToFixed, IsExactForLargeCoordinates) {
  EXPECT_EQ(ToFixed(100000.5F), 25600128);
  EXPECT_EQ(ToFixed(-65535.75F), -16777152);  // 65535 * 256 + 192
}

TEST(ToFixed, ClampsAndRejectsNaN) {
  EXPECT_EQ(ToFixed(1.0e9F), 1048576 * 256);
  EXPECT_EQ(ToFixed(-std::numeric_limits<float>::max()), -1048576 * 256);
  EXPECT_EQ(ToFixed(std::numeric_limits<float>::infinity()), 1048576 * 256);
  EXPECT_EQ(ToFixed(std::numeric_limits<float>::quiet_NaN()), 0);
}

TEST(FixedPointDivision, RoundsTowardsTheRightInfinity) {
  EXPECT_EQ(FloorDiv(7, 2), 3);
  EXPECT_EQ(FloorDiv(-7, 2), -4);
  EXPECT_EQ(FloorDiv(-8, 2), -4);
  EXPECT_EQ(CeilDiv(7, 2), 4);
  EXPECT_EQ(CeilDiv(-7, 2), -3);
  EXPECT_EQ(CeilDiv(8, 2), 4);
}

TEST(SetupTriangle, RejectsDegenerateTriangles) {
  EXPECT_FALSE(SetupTriangle({Pixels(0, 0), Pixels(4, 4), Pixels(8, 8)}).has_value());
  EXPECT_FALSE(SetupTriangle({Pixels(1, 1), Pixels(1, 1), Pixels(5, 2)}).has_value());
}

TEST(SetupTriangle, NormalizesTheWinding) {
  const TriangleSetup clockwise = Prepare(Pixels(0, 0), Pixels(8, 0), Pixels(0, 8));
  const TriangleSetup counter = Prepare(Pixels(0, 0), Pixels(0, 8), Pixels(8, 0));
  EXPECT_EQ(clockwise.area, 8 * 8 * 256 * 256);
  EXPECT_EQ(counter.area, clockwise.area);
  EXPECT_EQ(clockwise.vertex_order, (std::array<int, 3>{0, 1, 2}));
  EXPECT_EQ(counter.vertex_order, (std::array<int, 3>{0, 2, 1}));
  CoverageGrid first(10, 10);
  first.Add(clockwise);
  CoverageGrid second(10, 10);
  second.Add(counter);
  EXPECT_EQ(first.Counts(), second.Counts());
  // Centres strictly below the hypotenuse x + y = 8, which is neither a top nor a left edge.
  EXPECT_EQ(std::accumulate(first.Counts().begin(), first.Counts().end(), 0), 28);
}

TEST(SetupTriangle, MakesEachEdgeTheWeightOfTheOppositeVertex) {
  // Vertices on the centres of pixels (1, 1), (9, 3) and (4, 7), so edge values there are exact.
  const TriangleSetup setup = Prepare(Pixels(1.5F, 1.5F), Pixels(9.5F, 3.5F), Pixels(4.5F, 7.5F));
  const std::int64_t area = setup.area;
  EXPECT_EQ(setup.edges[0].At(1, 1), area);
  EXPECT_EQ(setup.edges[0].At(9, 3), 0);
  EXPECT_EQ(setup.edges[0].At(4, 7), 0);
  EXPECT_EQ(setup.edges[1].At(1, 1), 0);
  EXPECT_EQ(setup.edges[1].At(9, 3), area);
  EXPECT_EQ(setup.edges[1].At(4, 7), 0);
  EXPECT_EQ(setup.edges[2].At(1, 1), 0);
  EXPECT_EQ(setup.edges[2].At(9, 3), 0);
  EXPECT_EQ(setup.edges[2].At(4, 7), area);
}

TEST(SetupTriangle, StepsEdgesPerPixel) {
  const TriangleSetup setup = Prepare(Pixels(0.3F, 0.7F), Pixels(20.1F, 3.9F), Pixels(6.6F, 15.2F));
  for (const EdgeFunction& edge : setup.edges) {
    EXPECT_EQ(edge.At(5, 4) - edge.At(4, 4), edge.step_x);
    EXPECT_EQ(edge.At(4, 5) - edge.At(4, 4), edge.step_y);
  }
}

TEST(SetupTriangle, BoundsThePixelCentresInside) {
  EXPECT_EQ(Prepare(Pixels(0, 0), Pixels(8, 0), Pixels(0, 8)).bounds, (Rect{0, 0, 8, 8}));
  EXPECT_EQ(Prepare(Pixels(0.5F, 0.5F), Pixels(4.5F, 0.5F), Pixels(0.5F, 4.5F)).bounds,
            (Rect{0, 0, 5, 5}));
  EXPECT_EQ(Prepare(Pixels(-3.2F, -1.0F), Pixels(2.0F, -1.0F), Pixels(-3.2F, 1.4F)).bounds,
            (Rect{-3, -1, 5, 2}));
  EXPECT_TRUE(Prepare(Pixels(0.6F, 0.6F), Pixels(1.4F, 0.6F), Pixels(0.6F, 1.4F)).bounds.Empty());
}

TEST(TopLeftRule, OwnsTopAndLeftEdgesOnly) {
  // A square whose edges run through pixel centres: rows and columns on the top and left edges
  // belong to it, those on the bottom and right edges do not.
  CoverageGrid grid(6, 6);
  grid.Add(Prepare(Pixels(0.5F, 0.5F), Pixels(4.5F, 0.5F), Pixels(4.5F, 4.5F)));
  grid.Add(Prepare(Pixels(0.5F, 0.5F), Pixels(4.5F, 4.5F), Pixels(0.5F, 4.5F)));
  EXPECT_EQ(grid.FirstMismatch({0, 0, 4, 4}), "");
}

// A grid of vertices on half-pixel multiples (centres, edges and in between, so ties are
// frequent), with a fixed border.
std::vector<std::vector<FixedPoint>> JitteredGrid(int cells) {
  Random random(1234);  // fixed seed: the test is deterministic
  std::vector<std::vector<FixedPoint>> grid(static_cast<std::size_t>(cells) + 1);
  for (int j = 0; j <= cells; ++j) {
    for (int i = 0; i <= cells; ++i) {
      const bool border = i == 0 || j == 0 || i == cells || j == cells;
      const auto jitter = [&] {
        return border ? 0.0F : 0.5F * static_cast<float>(random.NextInt(-3, 3));
      };
      const float x = 4.0F + (static_cast<float>(i) * 9.0F) + jitter();
      const float y = 4.0F + (static_cast<float>(j) * 9.0F) + jitter();
      grid[static_cast<std::size_t>(j)].push_back(Pixels(x, y));
    }
  }
  return grid;
}

TEST(TopLeftRule, CoversAJitteredMeshExactlyOnce) {
  // Two triangles per cell with alternating diagonals: every pixel centre inside the mesh's
  // outer square [4, 58]^2 is covered exactly once.
  constexpr int kCells = 6;
  const std::vector<std::vector<FixedPoint>> v = JitteredGrid(kCells);
  CoverageGrid grid(64, 64);
  for (std::size_t j = 0; j < kCells; ++j) {
    for (std::size_t i = 0; i < kCells; ++i) {
      const FixedPoint a = v[j][i];
      const FixedPoint b = v[j][i + 1];
      const FixedPoint c = v[j + 1][i + 1];
      const FixedPoint d = v[j + 1][i];
      const bool down = (i + j) % 2 == 0;
      grid.Add(down ? Prepare(a, b, c) : Prepare(a, b, d));
      grid.Add(down ? Prepare(a, c, d) : Prepare(b, c, d));
    }
  }
  EXPECT_EQ(grid.FirstMismatch({4, 4, 54, 54}), "");
}

TEST(TopLeftRule, CoversAFanAroundAPixelCentreExactlyOnce) {
  // Eight triangles meeting at a vertex that is itself a pixel centre.
  const FixedPoint centre = Pixels(8.5F, 8.5F);
  const std::array<FixedPoint, 8> ring{
      Pixels(0.5F, 0.5F),   Pixels(8.5F, 0.5F),  Pixels(16.5F, 0.5F), Pixels(16.5F, 8.5F),
      Pixels(16.5F, 16.5F), Pixels(8.5F, 16.5F), Pixels(0.5F, 16.5F), Pixels(0.5F, 8.5F)};
  CoverageGrid grid(20, 20);
  for (std::size_t i = 0; i < ring.size(); ++i) {
    grid.Add(Prepare(centre, ring[i], ring[(i + 1) % ring.size()]));
  }
  EXPECT_EQ(grid.FirstMismatch({0, 0, 16, 16}), "");
}

}  // namespace
}  // namespace dsb::render
