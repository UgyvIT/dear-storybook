// settings.json: the JSON form of Settings, read tolerantly.

#include <cmath>
#include <format>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "settings.h"

namespace dsb::app_ui {
namespace {

// Larger than any display, small enough that a corrupt value cannot ask for a huge window.
constexpr long long kMaxWindowExtent = 16384;

constexpr int kSettingsVersion = 1;

Error Invalid(std::string message, std::string pointer) {
  return Error{.code = ErrorCode::kInvalidArgument,
               .message = std::move(message),
               .context = std::move(pointer)};
}

// A finite number a float can hold: a larger double does not convert to one.
bool IsFloat(const Json& value) {
  if (!value.is_number()) {
    return false;
  }
  const auto number = value.get<double>();
  return std::isfinite(number) && std::abs(number) <= std::numeric_limits<float>::max();
}

// Reads the members of one object into values that already hold the defaults. A missing
// member leaves its value alone; a damaged one does too, and adds a warning.
class TolerantReader {
 public:
  TolerantReader(const Json& object, std::string pointer, std::vector<std::string>* warnings)
      : object_(&object), reader_(object, std::move(pointer)), warnings_(warnings) {}

  void Read(std::string_view key, std::string& value) const {
    Keep(reader_.String(key, value), value);
  }
  void Read(std::string_view key, bool& value) const { Keep(reader_.Bool(key, value), value); }
  void Read(std::string_view key, std::vector<std::string>& value) const {
    if (reader_.Has(key)) {
      Keep(reader_.StringArray(key), value);
    }
  }

  // A finite number in [min, max]; nothing else is usable as a zoom.
  void Read(std::string_view key, float& value, float min, float max) const {
    const Expected<double> number = reader_.Number(key, value);
    if (!number) {
      Warn(number.error());
    } else if (!std::isfinite(*number) || *number < min || *number > max) {
      Warn(OutOfRange(key, min, max));
    } else {
      value = static_cast<float>(*number);
    }
  }

  void Read(std::string_view key, int& value, long long min, long long max) const {
    const Expected<long long> number = reader_.Int(key, value);
    if (!number) {
      Warn(number.error());
    } else if (*number < min || *number > max) {
      Warn(OutOfRange(key, min, max));
    } else {
      value = static_cast<int>(*number);
    }
  }

  void Read(std::string_view key, ChromeTheme& value) const {
    std::string name(ChromeThemeName(value));
    Read(key, name);
    if (const std::optional<ChromeTheme> theme = ParseChromeTheme(name)) {
      value = *theme;
    } else {
      Warn(Invalid(std::format("Unknown chrome theme '{}'", name), reader_.PointerTo(key)));
    }
  }

  void Read(std::string_view key, ImVec2& value) const {
    const Json* member = Member(key);
    if (member == nullptr) {
      return;
    }
    if (!member->is_array() || member->size() != 2 || !IsFloat(member->at(0))
        || !IsFloat(member->at(1))) {
      Warn(Invalid(std::format("Expected [x, y] for '{}'", key), reader_.PointerTo(key)));
      return;
    }
    value = ImVec2(member->at(0).get<float>(), member->at(1).get<float>());
  }

  // A reader for the object `key`, or nullopt when it is missing or not an object.
  [[nodiscard]] std::optional<TolerantReader> Child(std::string_view key) const {
    const Json* member = Member(key);
    if (member == nullptr) {
      return std::nullopt;
    }
    if (!member->is_object()) {
      Warn(Invalid(std::format("Expected an object for '{}', got {}", key, JsonTypeName(*member)),
                   reader_.PointerTo(key)));
      return std::nullopt;
    }
    return TolerantReader(*member, reader_.PointerTo(key), warnings_);
  }

  void Warn(const Error& error) const {
    if (warnings_ != nullptr) {
      warnings_->push_back(std::format("{}: {} (at {}); using the default", kSettingsFileName,
                                       error.message, error.context));
    }
  }

 private:
  template <class T>
  void Keep(Expected<T> read, T& value) const {
    if (read) {
      value = std::move(*read);
    } else {
      Warn(read.error());
    }
  }

  [[nodiscard]] const Json* Member(std::string_view key) const {
    if (!object_->is_object()) {
      return nullptr;
    }
    const auto found = object_->find(key);
    return found == object_->end() ? nullptr : &*found;
  }

  template <class N>
  [[nodiscard]] Error OutOfRange(std::string_view key, N min, N max) const {
    return Invalid(std::format("Expected '{}' between {} and {}", key, min, max),
                   reader_.PointerTo(key));
  }

  const Json* object_;  // never null
  JsonObjectReader reader_;
  std::vector<std::string>* warnings_;
};

Json CanvasToJson(const CanvasOptions& canvas) {
  return Json{{"zoom", canvas.zoom},
              {"fit", canvas.fit},
              {"rulers", canvas.rulers},
              {"grid", canvas.grid},
              {"frame", canvas.frame},
              {"pan", Json::array({canvas.pan.x, canvas.pan.y})},
              {"background", canvas.background}};
}

void ReadCanvas(const TolerantReader& reader, CanvasOptions& canvas) {
  reader.Read("zoom", canvas.zoom, kMinZoom, kMaxZoom);
  reader.Read("fit", canvas.fit);
  reader.Read("rulers", canvas.rulers);
  reader.Read("grid", canvas.grid);
  reader.Read("frame", canvas.frame);
  reader.Read("pan", canvas.pan);
  reader.Read("background", canvas.background);
}

// The interface size: only the steps the workbench offers, so the toolbar can show it.
void ReadUiScale(const TolerantReader& reader, Settings& settings) {
  int percent = settings.ui_scale_percent;
  reader.Read("uiScale", percent, kUiScaleSteps.front(), kUiScaleSteps.back());
  if (IsUiScaleStep(percent)) {
    settings.ui_scale_percent = percent;
  } else {
    reader.Warn(
        Invalid(std::format("The interface size {}% is not one of the offered sizes", percent),
                "/uiScale"));
  }
}

void ReadWindow(const TolerantReader& reader, Settings& settings) {
  reader.Read("width", settings.window_width, 0, kMaxWindowExtent);
  reader.Read("height", settings.window_height, 0, kMaxWindowExtent);
}

}  // namespace

Json SettingsToJson(const Settings& settings) {
  return Json{
      {"version", kSettingsVersion},
      {"selectedStory", settings.selected_story_id},
      {"mode", settings.mode},
      {"chromeTheme", ChromeThemeName(settings.chrome_theme)},
      {"uiScale", settings.ui_scale_percent},
      {"canvas", CanvasToJson(settings.canvas)},
      {"favourites", settings.favourites},
      {"recents", settings.recents},
      {"window", Json{{"width", settings.window_width}, {"height", settings.window_height}}},
  };
}

Settings SettingsFromJson(const Json& json, std::vector<std::string>* warnings) {
  Settings settings;
  const TolerantReader reader(json, "", warnings);
  if (!json.is_object()) {
    reader.Warn(Invalid(std::format("Expected an object, got {}", JsonTypeName(json)), "/"));
    return settings;
  }
  reader.Read("selectedStory", settings.selected_story_id);
  reader.Read("mode", settings.mode);
  reader.Read("chromeTheme", settings.chrome_theme);
  ReadUiScale(reader, settings);
  if (const std::optional<TolerantReader> canvas = reader.Child("canvas")) {
    ReadCanvas(*canvas, settings.canvas);
  }
  reader.Read("favourites", settings.favourites);
  reader.Read("recents", settings.recents);
  if (const std::optional<TolerantReader> window = reader.Child("window")) {
    ReadWindow(*window, settings);
  }
  return settings;
}

}  // namespace dsb::app_ui
