#pragma once

#include <filesystem>

#include "dsb/core/registry.h"

namespace dsb::testing {

/// A private registry of fixture stories for tests of the services and the front ends, built
/// from the sample props:
///
/// - Display/Status badge (sample::BadgeProps), doc "Shows the state of an order.", drawn by
///   the function StatusBadge:
///   Stories draw their text.
///   - Default;
///   - Warning: tone Warning, text "Waiting for truck";
///   - Long text: doc "Wraps at maxWidth.", a long text with maxWidth 120, its own modes
///     ("dark", "light,compact"), a budget of 2000 vertices, a snapshot threshold of 0.2,
///     a play script and its own render function, which wraps at maxWidth, logs the warning
///     "text wraps" and reports the action "measured" with the count, every frame.
/// - Layout/Card (sample::CardProps), doc "A framed group.", with the implicit Default story:
///   the title and a button; it throws at scale 200, to test failing renders.
///
/// The components record fixture_storybook.cpp as their story file unless the constructor is
/// given another one: tests that save stories pass a file in a temporary directory, so that
/// nothing is ever appended to the test sources.
class FixtureStorybook {
 public:
  FixtureStorybook();
  explicit FixtureStorybook(const std::filesystem::path& story_file);

  [[nodiscard]] const Registry& Get() const noexcept { return registry_; }
  /// For tests that add to the registry, such as a registration error.
  [[nodiscard]] Registry& Edit() noexcept { return registry_; }

 private:
  Registry registry_;
};

}  // namespace dsb::testing
