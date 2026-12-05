#include "greeting.h"

#include <imgui.h>

namespace consumer {

bool Greeting(const GreetingProps& props) {
  ImGui::Text("Hello, %.*s%s", static_cast<int>(props.name.size()), props.name.data(),
              props.loud ? "!" : ".");
  return ImGui::Button("Wave");
}

}  // namespace consumer
