// PageAddress in the browser (Emscripten).

#include <cstdlib>
#include <memory>
#include <string>

#include <emscripten/em_js.h>

#include "page_address.h"

EM_JS_DEPS(dsb_page_address, "$stringToNewUTF8");

// A malloc'd copy of the page's address without its query or fragment. JavaScript, which neither
// clang-format nor clang-tidy can read.
// clang-format off
// NOLINTBEGIN
EM_JS(char*, dsb_page_address, (), {
  return stringToNewUTF8(location.origin + location.pathname);
});
// NOLINTEND
// clang-format on

namespace dsb::cli {

std::string PageAddress() {
  const std::unique_ptr<char, decltype(&std::free)> address(dsb_page_address(), &std::free);
  return address == nullptr ? std::string() : std::string(address.get());
}

}  // namespace dsb::cli
