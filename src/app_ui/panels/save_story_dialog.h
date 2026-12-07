#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "dsb/base/error.h"
#include "dsb/base/json.h"
#include "dsb/services/workbench_service.h"

#include "theme/tokens.h"

namespace dsb::app_ui {

/// The "Save as story" dialog: a name, the generated C++ block as a live preview, "Copy code"
/// and, when the story file accepts it, "Append to file". Saving needs a rebuild before the new
/// story shows up, so the dialog only reports what it wrote. It stays in the middle of the
/// window and within it, narrower and with its buttons in rows on a phone.
class SaveStoryDialog {
 public:
  /// Opens the dialog for `story_id` with `args`, the overrides to save.
  void Open(std::string story_id, Json args);

  /// Draws the dialog while it is open; call every frame from the panel that opened it.
  void Draw(const Tokens& tokens, const services::WorkbenchService& service);

  /// What the last "Append to file" did, for the panel to show while `story_id` is the story it
  /// saved from; empty before any and for every other story, beside which it would read as
  /// theirs.
  [[nodiscard]] std::string_view LastSaved(std::string_view story_id) const noexcept {
    return story_id == saved_from_ ? std::string_view(last_saved_) : std::string_view();
  }

 private:
  void Refresh(const services::WorkbenchService& service);
  // `width`: the fields', as FieldWidth gives it.
  void DrawPreview(const Tokens& tokens, float width) const;
  void DrawButtons(const Tokens& tokens, const services::WorkbenchService& service, float width);
  void Append(const services::WorkbenchService& service);
  // The request for the story, name and args the dialog holds.
  [[nodiscard]] services::SaveStoryParams Params(bool apply) const;

  bool open_requested_ = false;
  std::string story_;
  Json args_;
  std::string name_;
  std::optional<services::SaveStoryResult> preview_;
  std::optional<Error> error_;
  std::string last_saved_;
  std::string saved_from_;
};

}  // namespace dsb::app_ui
