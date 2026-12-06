#pragma once

#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/describe/field.h"

namespace dsb::describe {

/// The comment line that starts a saved story's block in its story file:
/// "// dsb:saved-story display-status-badge--waiting-for-truck". Saving looks for it to refuse
/// saving the same story twice.
[[nodiscard]] std::string SavedStoryMarker(std::string_view story_id);

/// The variable a saved story is declared as: "kSaved" followed by PascalCaseName(story id),
/// such as kSavedDisplayStatusBadgeWaitingForTruck. Ids that differ only in their dashes, such
/// as "...--waiting-2" and "...--waiting2", give the same variable.
[[nodiscard]] std::string SavedStoryVariable(std::string_view story_id);

/// What a saved story is declared with, besides its args.
struct SavedStory {
  std::string_view component{};   ///< The component's title: "Display/Status badge".
  std::string_view from{};        ///< The name of the story it was saved from.
  std::string_view name{};        ///< The new story's name; its id derives from it.
  std::string_view props_type{};  ///< Qualified, as TypeName spells it: "sample::BadgeProps".
};

/// The C++ block that declares a saved story, to be appended to the component's story file
/// (which already includes <dsb/dsb.h> and the props' header):
///
///     // dsb:saved-story display-status-badge--waiting-for-truck
///     namespace sample {
///     static const dsb::ExtraStories<BadgeProps> kSavedDisplayStatusBadgeWaitingForTruck{
///         .component = "Display/Status badge",
///         .from = "Long text",
///         .stories = {{.name = "Waiting for truck",
///                      .args = [](BadgeProps& props) {
///                        props = {.text = "Waiting for truck", .tone = Tone::Warning};
///                      }}},
///     };
///     }  // namespace sample
///
/// It starts with SavedStoryMarker, ends with a newline and uses LF line ends. The args are
/// the members of `args` that differ from `defaults` (see BuildCppInitializer), assigned over
/// Props{} because ExtraStories does not inherit args; without differences `.args` is left
/// out. The declaration sits in the props' namespace, as the snippet's type and enumerator
/// names are unqualified; the variable is "kSaved" followed by PascalCaseName(story id).
///
/// Fails with kUnsupported when the props type cannot be named from a namespace: a template
/// instantiation, an unnamed type, or a type declared inside a function. Props nested in a
/// class cannot be told by name from props in a namespace; they get a namespace block that
/// does not compile, so declare props at namespace scope.
[[nodiscard]] Expected<std::string> BuildSavedStoryCode(const SavedStory& story,
                                                        const FieldTree& args,
                                                        const FieldTree& defaults);

}  // namespace dsb::describe
