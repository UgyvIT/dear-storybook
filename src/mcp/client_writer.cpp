#include "client_writer.h"

#include <mutex>
#include <optional>
#include <string_view>
#include <utility>

#include "dsb/base/log.h"

namespace dsb::mcp {

void ClientWriter::Attach(Transport& client) {
  const std::scoped_lock lock(mutex_);
  client_ = &client;
}

std::optional<Error> ClientWriter::Detach() {
  const std::scoped_lock lock(mutex_);
  client_ = nullptr;
  return failure_;
}

void ClientWriter::Write(std::string_view line) {
  const std::scoped_lock lock(mutex_);
  if (client_ == nullptr || failure_) {
    return;
  }
  if (Expected<void> written = client_->Write(line); !written) {
    LogError("mcp", "{}", written.error().message);
    failure_ = std::move(written).error();
  }
}

bool ClientWriter::Failed() const {
  const std::scoped_lock lock(mutex_);
  return failure_.has_value();
}

}  // namespace dsb::mcp
