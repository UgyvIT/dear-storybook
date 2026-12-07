#include "attribute_plane.h"

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "dsb/base/random.h"

#include "fixed_point.h"

namespace dsb::render {
namespace {

constexpr std::array<FixedPoint, 3> kTriangle{{{256, 512}, {2816, 768}, {1024, 3328}}};

// f(x, y) = 0.75 + x / 1024 - y / 2048 with dyadic coefficients: every step is exact.
double Linear(std::int64_t x, std::int64_t y) {
  return 0.75 + (static_cast<double>(x) / 1024.0) - (static_cast<double>(y) / 2048.0);
}

std::array<double, 3> LinearAt(const std::array<FixedPoint, 3>& positions) {
  return {Linear(positions[0].x, positions[0].y), Linear(positions[1].x, positions[1].y),
          Linear(positions[2].x, positions[2].y)};
}

TEST(AttributePlane, ReproducesTheAnchorValueExactly) {
  const AttributePlane plane = MakeAttributePlane(kTriangle, {0.3, 0.9, -0.2});
  EXPECT_EQ(plane.At(kTriangle[0].x, kTriangle[0].y), 0.3);
}

TEST(AttributePlane, InterpolatesLinearFunctionsExactly) {
  const AttributePlane plane = MakeAttributePlane(kTriangle, LinearAt(kTriangle));
  EXPECT_EQ(plane.step_x, 1.0 / 1024.0);
  EXPECT_EQ(plane.step_y, -1.0 / 2048.0);
  for (const auto [x, y] : {std::array<std::int64_t, 2>{0, 0}, {128, 640}, {5000, -300}}) {
    EXPECT_EQ(plane.At(x, y), Linear(x, y)) << x << ", " << y;
  }
}

TEST(AttributePlane, IsIndependentOfTheWinding) {
  const AttributePlane forward = MakeAttributePlane(kTriangle, LinearAt(kTriangle));
  const std::array<FixedPoint, 3> reversed{kTriangle[0], kTriangle[2], kTriangle[1]};
  const AttributePlane backward = MakeAttributePlane(reversed, LinearAt(reversed));
  EXPECT_EQ(forward.step_x, backward.step_x);
  EXPECT_EQ(forward.step_y, backward.step_y);
  for (const auto [x, y] : {std::array<std::int64_t, 2>{0, 0}, {128, 640}, {5000, -300}}) {
    EXPECT_EQ(backward.At(x, y), forward.At(x, y)) << x << ", " << y;  // anchor and origin too
  }
}

TEST(AttributePlane, HasNoSlopeForConstantValues) {
  const AttributePlane plane = MakeAttributePlane(kTriangle, {0.4, 0.4, 0.4});
  EXPECT_EQ(plane.step_x, 0.0);
  EXPECT_EQ(plane.step_y, 0.0);
  EXPECT_EQ(plane.At(99999, -99999), 0.4);
}

// An axis-aligned rectangle a, b, c, d (a and c opposite) with u depending only on x and v
// only on y, traversed clockwise (a -> b horizontal) or counter-clockwise (a -> b vertical).
struct Rectangle {
  FixedPoint a, b, c, d;
  double u_left = 0.0, u_right = 0.0, v_top = 0.0, v_bottom = 0.0;

  [[nodiscard]] double U(FixedPoint p) const { return p.x == a.x ? u_left : u_right; }
  [[nodiscard]] double V(FixedPoint p) const { return p.y == a.y ? v_top : v_bottom; }
};

Rectangle RandomRectangle(Random& random) {
  const auto coordinate = [&](long long min, long long max) {
    return static_cast<std::int32_t>(random.NextInt(min, max));
  };
  const std::int32_t x0 = coordinate(-100000, 100000);
  const std::int32_t y0 = coordinate(-100000, 100000);
  const std::int32_t x1 = x0 + coordinate(1, 200000);
  const std::int32_t y1 = y0 + coordinate(1, 200000);
  const bool clockwise = random.NextBool();
  return {.a = {x0, y0},
          .b = clockwise ? FixedPoint{x1, y0} : FixedPoint{x0, y1},
          .c = {x1, y1},
          .d = clockwise ? FixedPoint{x0, y1} : FixedPoint{x1, y0},
          .u_left = random.NextDouble(),
          .u_right = random.NextDouble(),
          .v_top = random.NextDouble(),
          .v_bottom = random.NextDouble()};
}

// Whether triangles (a, b, c) and (a, c, d) give bit-identical planes for an attribute.
template <class ValueOf>
::testing::AssertionResult SamePlanes(const Rectangle& r, ValueOf value_of) {
  const AttributePlane first =
      MakeAttributePlane({r.a, r.b, r.c}, {value_of(r.a), value_of(r.b), value_of(r.c)});
  const AttributePlane second =
      MakeAttributePlane({r.a, r.c, r.d}, {value_of(r.a), value_of(r.c), value_of(r.d)});
  if (first.origin == second.origin && first.step_x == second.step_x
      && first.step_y == second.step_y) {
    return ::testing::AssertionSuccess();
  }
  return ::testing::AssertionFailure()
         << "steps (" << first.step_x << ", " << first.step_y << ") and (" << second.step_x << ", "
         << second.step_y << ")";
}

// The property the quad fast path relies on: both triangles of such a rectangle interpolate
// every attribute bit-identically.
TEST(AttributePlane, AgreesAcrossTheTwoTrianglesOfARectangle) {
  Random random(77);  // fixed seed: the test is deterministic
  for (int i = 0; i < 2000; ++i) {
    const Rectangle r = RandomRectangle(random);
    ASSERT_TRUE(SamePlanes(r, [&](FixedPoint p) { return r.U(p); })) << "rectangle " << i;
    ASSERT_TRUE(SamePlanes(r, [&](FixedPoint p) { return r.V(p); })) << "rectangle " << i;
  }
}

}  // namespace
}  // namespace dsb::render
