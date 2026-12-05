#pragma once

#include <string_view>

namespace consumer {

struct GreetingProps {
  std::string_view name = "world";
  bool loud = false;  ///< Ends the greeting with an exclamation mark.
};

/// Says hello to `props.name`; returns whether the wave button was clicked.
bool Greeting(const GreetingProps& props);

template <class V>
void Describe(GreetingProps& p, V& v) {
  v.field("name", p.name).doc("Who is greeted.");
  v.field("loud", p.loud);
}

}  // namespace consumer
