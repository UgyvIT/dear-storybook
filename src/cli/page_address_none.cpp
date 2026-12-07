// PageAddress outside a browser.

#include <string>

#include "page_address.h"

namespace dsb::cli {

// NOLINTNEXTLINE(modernize-use-string-view): the browser's variant builds the address at run time.
std::string PageAddress() {
  return {};
}

}  // namespace dsb::cli
