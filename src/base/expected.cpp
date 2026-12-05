#include "dsb/base/expected.h"

#include <cstdio>
#include <cstdlib>

namespace dsb::detail {

void ExpectedAccessFailure(const char* what) noexcept {
  std::fputs("dsb: fatal: ", stderr);
  std::fputs(what, stderr);
  std::fputc('\n', stderr);
  std::abort();
}

}  // namespace dsb::detail
