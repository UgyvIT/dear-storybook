#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/error.h"
#include "dsb/services/workbench_service.h"

#include "panels/props_rows.h"

namespace dsb::app_ui {

/// A story of the gallery: what its card shows and opens.
struct GalleryStory {
  std::string id{};
  std::string name{};

  bool operator==(const GalleryStory&) const = default;
};

/// What the Docs panel shows about one story.
struct DocsPage {
  services::StoryInfo info{};
  /// The component's props with the props' own defaults (not the story's values), as a
  /// reference reads.
  std::vector<PropRow> props{};
  std::vector<GalleryStory> stories{};  ///< The component's stories in declaration order.
};

/// The Docs panel's data, fetched from the service once per story rather than every frame:
/// GetStory and the schema are cheap, but not free, and the panel draws sixty times a second.
class DocsModel {
 public:
  /// Describes `story_id` from now on, asking `service` only when the story changed. An
  /// empty id shows nothing; a story the service cannot describe is a Failure().
  void Show(const services::WorkbenchService& service, std::string_view story_id);

  /// The story shown, or empty.
  [[nodiscard]] const std::string& StoryId() const noexcept { return story_id_; }
  /// The page of the story; null without a story or after a failure.
  [[nodiscard]] const DocsPage* Page() const noexcept { return page_ ? &*page_ : nullptr; }
  /// Why the story could not be described.
  [[nodiscard]] const std::optional<Error>& Failure() const noexcept { return failure_; }
  /// How many times the service was asked: a new page each time, so derived state (parsed
  /// docs, highlighted code) knows when to follow.
  [[nodiscard]] int Loads() const noexcept { return loads_; }

 private:
  std::string story_id_;
  std::optional<DocsPage> page_;
  std::optional<Error> failure_;
  int loads_ = 0;
};

}  // namespace dsb::app_ui
