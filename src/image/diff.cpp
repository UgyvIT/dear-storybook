#include "dsb/image/diff.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include "diff_antialias.h"
#include "diff_yiq.h"

namespace dsb {
namespace {

constexpr Rgba8 kDifferentColour{255, 0, 0, 255};
constexpr Rgba8 kAntialiasedColour{255, 255, 0, 255};
constexpr double kBaselineFade = 0.1;  // how visible the baseline stays under the markings

enum class PixelVerdict { kSame, kDifferent, kAntialiased };

// The threshold in [0, 1]: a story's own is not range-checked, and a NaN one is none, as a NaN
// allowance is.
double Threshold(double threshold) noexcept {
  return std::isnan(threshold) ? 0.0 : std::clamp(threshold, 0.0, 1.0);
}

class Comparison {
 public:
  Comparison(const Image& baseline, const Image& actual, const DiffOptions& options)
      : baseline_(&baseline),
        actual_(&actual),
        options_(&options),
        overlap_(Intersect(baseline.Bounds(), actual.Bounds())),
        max_distance_(detail::kMaxColorDistance * Square(Threshold(options.threshold))) {}

  DiffResult Run() {
    const Rect canvas = Union(baseline_->Bounds(), actual_->Bounds());
    result_.size_mismatch = baseline_->Bounds() != actual_->Bounds();
    result_.total_pixels = canvas.width * canvas.height;
    result_.diff_image = Image(canvas.width, canvas.height, kDifferentColour);
    for (int y = 0; y < canvas.height; ++y) {
      for (int x = 0; x < canvas.width; ++x) {
        Record(x, y, overlap_.Contains(x, y) ? Judge(x, y) : PixelVerdict::kDifferent);
      }
    }
    Summarize();
    return std::move(result_);
  }

 private:
  static double Square(double value) { return value * value; }

  [[nodiscard]] PixelVerdict Judge(int x, int y) const {
    if (detail::ColorDistance(baseline_->At(x, y), actual_->At(x, y)) <= max_distance_) {
      return PixelVerdict::kSame;
    }
    if (options_->ignore_antialiasing && !result_.size_mismatch
        && (detail::IsAntialiased(*baseline_, x, y, *actual_)
            || detail::IsAntialiased(*actual_, x, y, *baseline_))) {
      return PixelVerdict::kAntialiased;
    }
    return PixelVerdict::kDifferent;
  }

  void Record(int x, int y, PixelVerdict verdict) {
    Rgba8& marker = result_.diff_image.At(x, y);
    switch (verdict) {
      case PixelVerdict::kSame: {
        const std::uint8_t grey = detail::FadedGrey(baseline_->At(x, y), kBaselineFade);
        marker = {grey, grey, grey, 255};
        break;
      }
      case PixelVerdict::kAntialiased:
        marker = kAntialiasedColour;
        ++result_.antialiased_pixels;
        break;
      case PixelVerdict::kDifferent:
        marker = kDifferentColour;
        ++result_.diff_pixels;
        result_.diff_bounds = Union(result_.diff_bounds, {x, y, 1, 1});
        break;
    }
  }

  void Summarize() {
    result_.diff_ratio = result_.total_pixels == 0
                             ? 0.0
                             : static_cast<double>(result_.diff_pixels) / result_.total_pixels;
    result_.passed = !result_.size_mismatch
                     && result_.diff_pixels <= AllowedDiffPixels(*options_, result_.total_pixels);
  }

  // Never null: set from references by the constructor; the objects outlive the comparison.
  const Image* baseline_;
  const Image* actual_;
  const DiffOptions* options_;
  Rect overlap_;
  double max_distance_;
  DiffResult result_;
};

}  // namespace

long long AllowedDiffPixels(const DiffOptions& options, int total_pixels) noexcept {
  const double ratio =
      std::isnan(options.max_diff_ratio) ? 0.0 : std::clamp(options.max_diff_ratio, 0.0, 1.0);
  // The product falls a few units in the last place short of the whole number a decimal share
  // stands for; a nudge far below one pixel keeps it from rounding down past it.
  constexpr double kNudge = 1.0 + 1e-12;
  const auto by_ratio = static_cast<long long>(
      std::floor(ratio * static_cast<double>(std::max(total_pixels, 0)) * kNudge));
  return std::max({static_cast<long long>(options.max_diff_pixels), by_ratio, 0LL});
}

DiffResult Compare(const Image& baseline, const Image& actual, const DiffOptions& options) {
  if (baseline == actual) {
    const int pixels = baseline.Width() * baseline.Height();
    return {.identical = true, .passed = true, .total_pixels = pixels};
  }
  return Comparison(baseline, actual, options).Run();
}

}  // namespace dsb
