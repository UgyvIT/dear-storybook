#include "dsb/base/error.h"

#include <string>
#include <string_view>

namespace dsb {

std::string_view ErrorCodeName(ErrorCode code) noexcept {
  switch (code) {
    case ErrorCode::kInvalidArgument:
      return "invalid_argument";
    case ErrorCode::kNotFound:
      return "not_found";
    case ErrorCode::kParse:
      return "parse_error";
    case ErrorCode::kIo:
      return "io_error";
    case ErrorCode::kUnsupported:
      return "unsupported";
    case ErrorCode::kFailedPrecondition:
      return "failed_precondition";
    case ErrorCode::kInternal:
      return "internal";
    case ErrorCode::kTimeout:
      return "timeout";
  }
  return "internal";
}

std::string Error::ToString() const {
  std::string text{ErrorCodeName(code)};
  text += ": ";
  text += message;
  if (!context.empty()) {
    text += " (at ";
    text += context;
    text += ')';
  }
  return text;
}

}  // namespace dsb
