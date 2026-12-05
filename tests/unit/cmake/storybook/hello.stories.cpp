// The smallest storybook: one component with its implicit Default story, built with
// dsb_add_storybook by the tests of the build helpers.

#include <string>
#include <string_view>

#include <imgui.h>

#include "dsb/dsb.h"

namespace {

struct HelloProps {
  std::string_view name = "world";
};

template <class V>
void Describe(HelloProps& p, V& v) {
  v.field("name", p.name);
}

void DrawHello(const HelloProps& props) {
  const std::string text = "Hello, " + std::string(props.name);
  ImGui::TextUnformatted(text.c_str());
}

// NOLINTNEXTLINE(bugprone-throwing-static-initialization): stories register at startup
const dsb::Component<HelloProps> kHello{
    .title = "Fixture/Hello",
    .render = [](HelloProps& props, dsb::Ctx& /*ctx*/) { DrawHello(props); },
};

}  // namespace
