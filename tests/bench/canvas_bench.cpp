// What the live canvas costs: every demo story stepped with the mouse sweeping its canvas, the
// way StoryHost steps it in the workbench, at pixel density 1 and 2. For each story it prints how
// many frames had to be rasterized again, the capture time (median and p95 over those frames)
// and the pixels per frame the canvas texture had to take. Timing is the machine's, so this is a
// tool, not a test; ctest only runs it for a few frames to keep it building and running.
//
//   dsb_canvas_bench [--frames N] [--filter GLOBS] [--density D]

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/harness/story_session.h"

namespace {

using Clock = std::chrono::steady_clock;

struct Options {
  int frames = 240;
  std::string filter;
  std::vector<float> densities{1.0F, 2.0F};
};

struct Result {
  int recaptured = 0;
  std::vector<double> capture_ms;
  std::int64_t uploaded_pixels = 0;
};

double Percentile(std::vector<double> values, int percent) {
  if (values.empty()) {
    return 0.0;
  }
  std::ranges::sort(values);
  return values[(values.size() - 1) * static_cast<std::size_t>(percent) / 100];
}

// The mouse crosses the canvas once and goes down and up 24 times on the way, so it passes over
// every control and off them again.
dsb::harness::FrameInput Sweep(const dsb::Rect& canvas, int frame, int frames, float density) {
  dsb::harness::FrameInput input;
  input.mouse_inside = true;
  const float along = static_cast<float>(frame) / static_cast<float>(frames);
  const float across = static_cast<float>(frame % 24) / 24.0F;
  input.mouse_x = static_cast<float>(canvas.x) + (static_cast<float>(canvas.width) * along);
  input.mouse_y = static_cast<float>(canvas.y) + (static_cast<float>(canvas.height) * across);
  input.pixel_density = density;
  return input;
}

bool Measure(dsb::harness::StorySession& session, const Options& options, float density,
             Result& result) {
  std::uint64_t version = 0;
  for (int frame = -5; frame < options.frames; ++frame) {  // five frames of warm-up
    const dsb::Rect canvas = session.Canvas();
    if (!session.Frame(Sweep(canvas, std::max(frame, 0), options.frames, density))) {
      return false;
    }
    const auto start = Clock::now();
    const dsb::Image& image = session.Capture();
    const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    if (frame < 0 || session.CaptureVersion() == version) {
      version = session.CaptureVersion();
      continue;
    }
    // What the canvas texture takes: the changed rectangle when the capture names the picture
    // it changed from, the whole image otherwise (ADR 0005).
    const dsb::harness::CaptureChange change = session.CaptureDamage();
    const dsb::Rect uploaded =
        change.since != 0 && change.since == version ? change.rect : image.Bounds();
    version = session.CaptureVersion();
    ++result.recaptured;
    result.capture_ms.push_back(ms);
    result.uploaded_pixels += static_cast<std::int64_t>(uploaded.width) * uploaded.height;
  }
  return true;
}

bool Run(const dsb::StoryEntry& story, dsb::HostAdapter& adapter, const Options& options) {
  for (const float density : options.densities) {
    dsb::harness::SessionConfig config;
    config.adapter = &adapter;
    config.mode.viewport = {.width = 1366, .height = 768, .preset = "laptop"};
    auto session = dsb::harness::StorySession::Create(story, config);
    Result result;
    if (!session || !Measure(**session, options, density, result)) {
      std::printf("FAILED %s at %.0fx\n", story.id.c_str(), static_cast<double>(density));
      return false;
    }
    std::printf(
        "%-44s %.0fx  rastered %3d/%d  capture median %7.2f p95 %7.2f ms  upload %8.0f px/frame\n",
        story.id.c_str(), static_cast<double>(density), result.recaptured, options.frames,
        Percentile(result.capture_ms, 50), Percentile(result.capture_ms, 95),
        static_cast<double>(result.uploaded_pixels) / options.frames);
  }
  return true;
}

template <class T>
bool Number(std::string_view text, T& out) {
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), out);
  return error == std::errc{} && end == text.data() + text.size();
}

bool Parse(int argc, char** argv, Options& options) {
  const std::vector<std::string_view> args(argv + 1, argv + argc);
  if (args.size() % 2 != 0) {
    return false;
  }
  for (std::size_t i = 0; i < args.size(); i += 2) {
    float density = 0.0F;
    if (args[i] == "--frames") {
      if (!Number(args[i + 1], options.frames) || options.frames <= 0) {
        return false;
      }
    } else if (args[i] == "--filter") {
      options.filter = args[i + 1];
    } else if (args[i] == "--density" && Number(args[i + 1], density) && density >= 1.0F) {
      options.densities = {density};
    } else {
      return false;
    }
  }
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    Options options;
    if (!Parse(argc, argv, options)) {
      std::fputs("usage: dsb_canvas_bench [--frames N] [--filter GLOBS] [--density D]\n", stderr);
      return 2;
    }
    const std::unique_ptr<dsb::HostAdapter> adapter = dsb::HostAdapterSlot::Global().Create();
    const auto stories = dsb::Registry::Global().MatchStories(options.filter);
    if (!adapter || stories.empty()) {
      std::fputs("no host adapter or no story\n", stderr);
      return 1;
    }
    bool ok = true;
    for (const dsb::StoryEntry* story : stories) {
      ok = Run(*story, *adapter, options) && ok;
    }
    return ok ? 0 : 1;
  } catch (const std::exception& error) {
    std::fputs(error.what(), stderr);
    return 1;
  }
}
