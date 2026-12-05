#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"

namespace dsb::mcp {

/// A concrete resource the server can read, as resources/list reports it.
struct Resource {
  /// Address, e.g. "dsb://conventions"; resources/read takes it back.
  std::string uri;
  /// Programmatic name.
  std::string name;
  /// Display name; left out when empty.
  std::string title{};
  /// What the resource holds, for the model; left out when empty.
  std::string description{};
  /// MIME type of the contents; left out when empty.
  std::string mime_type{};
};

/// A family of resources addressed by an RFC 6570 URI template, such as
/// "dsb://components/{id}", as resources/templates/list reports it.
struct ResourceTemplate {
  /// The RFC 6570 template; MatchUriTemplate reads level-1 templates back.
  std::string uri_template;
  /// Programmatic name.
  std::string name;
  /// Display name; left out when empty.
  std::string title{};
  /// What the family holds, for the model; left out when empty.
  std::string description{};
  /// MIME type shared by every matching resource; left out when empty.
  std::string mime_type{};
};

/// The contents of one resource read: text, or binary data that travels base64-encoded.
struct ResourceContents {
  /// The URI that was read (for a template, the concrete URI).
  std::string uri;
  /// MIME type; left out when empty.
  std::string mime_type{};
  /// The text; ignored for binary contents.
  std::string text{};
  /// The bytes of binary contents.
  std::vector<std::uint8_t> blob{};
  /// Whether the contents are `blob` rather than `text`.
  bool binary = false;

  /// Text contents.
  [[nodiscard]] static ResourceContents Text(std::string uri, std::string mime_type,
                                             std::string text);
  /// Binary contents.
  [[nodiscard]] static ResourceContents Binary(std::string uri, std::string mime_type,
                                               std::vector<std::uint8_t> blob);
};

/// The source of a server's resources. The server asks it on every request, so the lists may
/// change while the server runs. Calls come from one thread; exceptions become internal errors.
class ResourceProvider {
 public:
  ResourceProvider() = default;
  ResourceProvider(const ResourceProvider&) = delete;
  ResourceProvider& operator=(const ResourceProvider&) = delete;
  ResourceProvider(ResourceProvider&&) = delete;
  ResourceProvider& operator=(ResourceProvider&&) = delete;
  virtual ~ResourceProvider() = default;

  /// The concrete resources, in a stable order.
  [[nodiscard]] virtual std::vector<Resource> List() const = 0;

  /// The URI templates of resource families, in a stable order.
  [[nodiscard]] virtual std::vector<ResourceTemplate> Templates() const = 0;

  /// The contents at `uri`, which may be a listed URI or one matching a template. An unknown
  /// URI must fail with kNotFound (the protocol's resource-not-found error); kInvalidArgument
  /// is reported as invalid params and any other error as an internal error.
  [[nodiscard]] virtual Expected<std::vector<ResourceContents>> Read(
      std::string_view uri) const = 0;
};

/// Variable values extracted from a URI, by variable name.
using UriVariables = std::map<std::string, std::string, std::less<>>;

/// Matches `uri` against a URI template that uses simple expressions only (RFC 6570 level 1,
/// e.g. "dsb://schema/{id}"). Literal text must match exactly; each {name} matches a
/// non-empty run of characters up to the template's next literal character, never crossing
/// a '/', and its value is percent-decoded. Returns the variables, or nullopt if the URI does
/// not match (also for templates with other expression types or adjacent expressions).
[[nodiscard]] std::optional<UriVariables> MatchUriTemplate(std::string_view uri_template,
                                                           std::string_view uri);

}  // namespace dsb::mcp
