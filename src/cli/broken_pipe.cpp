#include "broken_pipe.h"

#include <csignal>

namespace dsb::cli {

void IgnoreBrokenPipe() noexcept {
#ifdef SIGPIPE
  static_cast<void>(std::signal(SIGPIPE, SIG_IGN));
#endif
}

}  // namespace dsb::cli
