#pragma once

#include "dsb/core/registry.h"

namespace dsb::services::testing {

/// A private registry for the service tests, built from the sample props:
///
/// - Display/Status badge (sample::BadgeProps), doc "Shows the state of an order.", drawn by
///   the function StatusBadge:
///   - Default;
///   - Warning: tone Warning, text "Waiting for truck";
///   - Long text: doc "Wraps at maxWidth.", a long text with maxWidth 120, its own modes
///     ("dark", "light,compact"), a budget of 2000 vertices, a snapshot threshold of 0.2,
///     a play script and its own render function.
/// - Layout/Card (sample::CardProps), doc "A framed group.", with the implicit Default story.
class ServiceStories {
 public:
  ServiceStories();

  [[nodiscard]] const Registry& Get() const noexcept { return registry_; }

 private:
  Registry registry_;
};

}  // namespace dsb::services::testing
