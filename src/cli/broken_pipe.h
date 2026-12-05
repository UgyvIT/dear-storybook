#pragma once

namespace dsb::cli {

/// Makes a write to a pipe whose reader has gone fail with an error instead of killing the
/// process. POSIX delivers SIGPIPE for such writes, and its default action ends the process
/// silently, before it could log why. Windows has no such signal; writes simply fail there.
/// Affects the whole process; the mcp command calls it before serving.
void IgnoreBrokenPipe() noexcept;

}  // namespace dsb::cli
