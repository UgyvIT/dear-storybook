#pragma once

// The one stb configuration, included before every stb header so that declarations and the
// implementation in stb_impl.cpp agree. Only PNG is compiled, without stdio: files are read
// and written by dsb/base/file_io.h, which writes atomically.

#include "dsb/image/image.h"

#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_MAX_DIMENSIONS dsb::kMaxImageExtent  // NOLINT(cppcoreguidelines-macro-usage)
#define STBI_WRITE_NO_STDIO

namespace dsb {
/// Forgets stb's last failure reason on this thread: stb does not set one when an allocation
/// fails, so the reason of an earlier failure would be reported instead. Defined in
/// stb_impl.cpp, where stb's variable is.
void ClearStbFailureReason() noexcept;
}  // namespace dsb
