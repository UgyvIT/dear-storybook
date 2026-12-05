#include "dsb/mcp/server.h"

#include <format>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/base/log.h"
#include "dsb/base/strings.h"
#include "dsb/mcp/json_rpc.h"

#include "dispatcher.h"
#include "lifecycle.h"
#include "method_table.h"

namespace dsb::mcp {
namespace {

constexpr std::string_view kLogCategory = "mcp";

std::string OversizedReply(std::size_t limit) {
  LogWarn(kLogCategory, "Discarded an incoming line over {} bytes", limit);
  return Serialize(ErrorResponse(
      std::nullopt,
      {.code = kInvalidRequest,
       .message = std::format("Message exceeds the limit of {} bytes and was discarded", limit)}));
}

}  // namespace

// Heap-allocated, so the method handlers can keep pointers to it while the Server moves.
struct Server::Impl {
  explicit Impl(ServerInfo server_info);

  // What the server offers; advertised by initialize and server/discover.
  [[nodiscard]] static Json Capabilities() { return Json::object(); }

  [[nodiscard]] std::optional<std::string> Handle(Message message) const;

  ServerInfo info;
  Json implementation;  // ImplementationJson(info), sent with every result
  MethodTable methods;
};

Server::Impl::Impl(ServerInfo server_info)
    : info(std::move(server_info)), implementation(ImplementationJson(info)) {
  methods.Add("initialize", {.handler = [this](const RequestContext& context) {
                return Initialize(context, info, Capabilities());
              }});
  methods.Add("ping",
              {.handler = [](const RequestContext&) -> MethodResult { return Json::object(); }});
  methods.Add("server/discover", {.kind = ResultKind::kCacheable,
                                  .handler = [this](const RequestContext&) -> MethodResult {
                                    return Discover(info, Capabilities());
                                  }});
}

std::optional<std::string> Server::Impl::Handle(Message message) const {
  if (auto* request = std::get_if<Request>(&message)) {
    LogDebug(kLogCategory, "Request {} '{}'", request->id.ToString(), request->method);
    return Serialize(Dispatch(methods, std::move(*request), implementation));
  }
  if (const auto* notification = std::get_if<Notification>(&message)) {
    HandleNotification(*notification);
    return std::nullopt;
  }
  LogDebug(kLogCategory, "Ignoring a response; this server sends no requests");
  return std::nullopt;
}

Server::Server(ServerInfo info) : impl_(std::make_unique<Impl>(std::move(info))) {}

Server::Server(Server&&) noexcept = default;

Server& Server::operator=(Server&&) noexcept = default;

Server::~Server() = default;

std::optional<std::string> Server::HandleLine(std::string_view line) {
  if (Trim(line).empty()) {
    return std::nullopt;
  }
  Expected<Message, MessageError> message = ParseMessage(line);
  if (!message) {
    MessageError& refusal = message.error();
    LogWarn(kLogCategory, "Refused a message: {}", refusal.error.message);
    return Serialize(ErrorResponse(std::move(refusal.id), std::move(refusal.error)));
  }
  return impl_->Handle(std::move(message).value());
}

Expected<void> Server::Run(Transport& transport) {
  LogInfo(kLogCategory, "{} {} is serving MCP", impl_->info.name, impl_->info.version);
  while (true) {
    const ReadResult read = transport.Read();
    std::optional<std::string> reply;
    if (read.status == ReadStatus::kEnd) {
      LogInfo(kLogCategory, "The input ended; stopping");
      return {};
    }
    if (read.status == ReadStatus::kOversized) {
      reply = OversizedReply(read.limit);
    } else {
      reply = HandleLine(read.line);
    }
    if (reply) {
      if (Expected<void> written = transport.Write(*reply); !written) {
        LogError(kLogCategory, "{}", written.error().message);
        return written;
      }
    }
  }
}

}  // namespace dsb::mcp
