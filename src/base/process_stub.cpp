// Child processes where there are none: the web build.

#include <filesystem>
#include <memory>

#include "process_native.h"

namespace dsb::process_native {
namespace {

Error Unsupported() {
  return Error{.code = ErrorCode::kUnsupported,
               .message = "This platform cannot start other programs"};
}

}  // namespace

Expected<std::unique_ptr<Child>> SpawnPiped(const ProcessSpec& /*spec*/) {
  return Unexpected(Unsupported());
}

Expected<int> SpawnDetached(const ProcessSpec& /*spec*/) {
  return Unexpected(Unsupported());
}

}  // namespace dsb::process_native

namespace dsb {

Expected<std::filesystem::path> CurrentExecutable() {
  return Unexpected(process_native::Unsupported());
}

}  // namespace dsb
