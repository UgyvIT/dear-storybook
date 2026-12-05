// Stories of demo::ui::TextField: empty and filled, with a helper, an error, disabled, and a
// password. The render writes edits back into the props.

#include "demo/ui/TextField.h"

#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::TextField;
using ui::TextFieldProps;

constexpr std::string_view kDoc =
    R"md(A text field takes a short, single-line value: a name, an email address, a search term. The
label above says what the value is; the placeholder shows an example and disappears as soon as
something is typed, so never put instructions there. Put them in the **helper** line instead.

When the value is wrong, set `error` to what is wrong and how to fix it ("Use at least three
characters"): it replaces the helper and outlines the field in the danger tone. `maxLength` adds
a counter. The field is controlled: it shows `value` and reports edits, and the caller stores
them.

```cpp
const auto name = demo::ui::TextField("##name", {.label = "Project name", .value = project.name});
if (name.changed) {
  project.name = std::string(name.value);
}
```
)md";

// The workbench's forced error state shows an error when the story has none of its own.
void DrawTextField(TextFieldProps& props, dsb::Ctx& ctx) {
  TextFieldProps shown = props;
  if (ctx.Forced().error && shown.error.empty()) {
    shown.error = "Something is wrong with this value.";
  }
  const ui::TextFieldResult result = TextField("##field", shown);
  if (result.changed) {
    props.value = result.value;
    ctx.Action("changed", result.value);
  }
}

const dsb::Component<TextFieldProps> kTextField{
    .title = "Inputs/Text field",
    .doc = kDoc,
    .render = DrawTextField,
    .stories = {
        {.name = "Empty"},
        {.name = "Filled", .args = [](TextFieldProps& p) { p.value = "Northwind Traders"; }},
        {.name = "With helper",
         .args =
             [](TextFieldProps& p) {
               p.helper = "Shown on invoices. You can change it later.";
               p.maxLength = 40;
             }},
        {.name = "Error",
         .args =
             [](TextFieldProps& p) {
               p.value = "NW";
               p.error = "Use at least three characters.";
             }},
        {.name = "Disabled",
         .args =
             [](TextFieldProps& p) {
               p.value = "Northwind Traders";
               p.helper = "Only owners can rename a project.";
               p.disabled = true;
             }},
        {.name = "Password",
         .args =
             [](TextFieldProps& p) {
               p.label = "Password";
               p.placeholder = {};
               p.value = "correct horse battery staple";
               p.password = true;
               p.helper = "At least twelve characters.";
             }},
    }};

}  // namespace
}  // namespace demo::storybook
