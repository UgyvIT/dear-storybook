#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/mcp/prompt.h"
#include "dsb/mcp/resource.h"
#include "dsb/mcp/skill.h"
#include "dsb/mcp/tool.h"
#include "dsb/mcp/transport.h"

namespace dsb::mcp {

/// How the server describes itself to clients.
struct ServerInfo {
  /// Programmatic name, e.g. "dearstorybook".
  std::string name;
  /// Display name; left out when empty.
  std::string title{};
  /// Implementation version, e.g. "0.1.0".
  std::string version;
  /// Guidance for the model on using the server; left out when empty.
  std::string instructions{};
};

/// An MCP server over newline-delimited JSON-RPC 2.0. It speaks both protocol eras (see
/// protocol.h) at once and keeps no session state: a legacy initialize only negotiates the
/// version, requests before it are served anyway, and a stateless request is checked against
/// the version it names. Every result carries "resultType": "complete" and the server's
/// identity in _meta; list, read and discover results add the caching hints of 2026-07-28.
/// Legacy clients receive the same fields, which their schema allows as unknown members.
///
/// Tools, resources, skills and prompts are what callers register. A capability is advertised, and
/// its methods answered, only once something is registered for it; until then its methods
/// are unknown (-32601), as MCP requires for capabilities a server does not declare. The one
/// exception: resources/read also serves the files of the skills added, through which the
/// skills extension reads them, even when no resource provider declares resources.
///
/// The server is not thread-safe: register everything first, then feed it one message at a
/// time.
class Server {
 public:
  explicit Server(ServerInfo info);
  Server(const Server&) = delete;
  Server& operator=(const Server&) = delete;
  Server(Server&&) noexcept;
  Server& operator=(Server&&) noexcept;
  ~Server();

  /// Offers `tool` through tools/list and tools/call; tools are listed in the order they are
  /// added. Fails as ToolRegistry::Add does, leaving the server unchanged.
  [[nodiscard]] Expected<void> AddTool(Tool tool);

  /// Serves resources from `provider` through resources/list, resources/templates/list and
  /// resources/read. Null withdraws the resources capability.
  void SetResourceProvider(std::unique_ptr<ResourceProvider> provider);

  /// Offers `skill` through skills/list, with its files at skill:// URIs through
  /// resources/read, and advertises the skills extension (kSkillsExtension). Fails as
  /// SkillRegistry::Add does, leaving the server unchanged.
  [[nodiscard]] Expected<void> AddSkill(const Skill& skill);

  /// Offers `prompt` through prompts/list and prompts/get. Fails as PromptRegistry::Add does,
  /// leaving the server unchanged.
  [[nodiscard]] Expected<void> AddPrompt(Prompt prompt);

  /// Handles one incoming line and returns the line to answer with, if any: a request gets
  /// exactly one response, a malformed line an error, and notifications, responses and blank
  /// lines get nothing. No exception escapes; a failing handler yields kInternalError.
  [[nodiscard]] std::optional<std::string> HandleLine(std::string_view line);

  /// Serves `transport` until its input ends. A line over the transport's limit is answered
  /// with kInvalidRequest. Fails only when a reply cannot be written.
  [[nodiscard]] Expected<void> Run(Transport& transport);

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace dsb::mcp
