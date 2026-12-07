#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "dsb/base/expected.h"

namespace dsb {

/// The project's JSON value type (include <nlohmann/json.hpp> to use it). Object members keep
/// their insertion order, so schemas, args and protocol messages read in declaration order and
/// serialize deterministically.
using Json = nlohmann::ordered_json;

/// The deepest nesting of arrays and objects ParseJson reads. nlohmann parses and destroys a
/// value without recursion, but copies and writes it with one call per level: far deeper
/// documents would overflow the stack there.
inline constexpr std::size_t kMaxJsonDepth = 512;

/// How deep the arrays and objects of JSON `text` nest, read without parsing it; brackets in
/// strings do not count. 0 for a scalar.
[[nodiscard]] std::size_t JsonNestingDepth(std::string_view text) noexcept;

/// Parses JSON text without throwing. Errors carry the parser's line and column in the message
/// and "byte <offset>" as context. Refuses a document nested deeper than kMaxJsonDepth and
/// numbers too big for a double.
[[nodiscard]] Expected<Json> ParseJson(std::string_view text);

/// Single-line serialization (no newlines anywhere; used for newline-delimited protocols).
/// Invalid UTF-8 inside strings is replaced with U+FFFD instead of throwing.
[[nodiscard]] std::string DumpJson(const Json& value);

/// Human-friendly serialization with two-space indentation and a trailing newline.
[[nodiscard]] std::string DumpJsonPretty(const Json& value);

/// Appends one reference token to a JSON pointer, escaping '~' and '/' (RFC 6901).
[[nodiscard]] std::string JsonPointerAppend(std::string_view pointer, std::string_view token);

/// Name of a JSON value's type as used in error messages: "string", "number", "object", ...
[[nodiscard]] std::string_view JsonTypeName(const Json& value) noexcept;

/// Typed, non-throwing access to the members of a JSON object. Every error names the offending
/// member by JSON pointer, so callers (CLI, MCP clients, agents) can correct their input.
class JsonObjectReader {
 public:
  /// `object` must outlive the reader. `pointer` locates the object inside its document.
  explicit JsonObjectReader(const Json& object, std::string pointer = "");

  /// The reader of `object` once it is checked to be a JSON object with no members outside
  /// `known`. Config files, requests and tool arguments are read through it, so a misspelt
  /// member is refused (with the closest name) instead of silently ignored.
  [[nodiscard]] static Expected<JsonObjectReader> Strict(const Json& object,
                                                         std::span<const std::string_view> known,
                                                         std::string pointer = "");

  /// Fails unless the value is a JSON object.
  [[nodiscard]] Expected<void> RequireObject() const;

  [[nodiscard]] bool Has(std::string_view key) const;

  [[nodiscard]] Expected<std::string> RequiredString(std::string_view key) const;
  [[nodiscard]] Expected<std::string> String(std::string_view key, std::string fallback) const;
  [[nodiscard]] Expected<bool> Bool(std::string_view key, bool fallback) const;
  /// An integer past what long long holds reads as its largest value, for a range check.
  [[nodiscard]] Expected<long long> Int(std::string_view key, long long fallback) const;
  [[nodiscard]] Expected<double> Number(std::string_view key, double fallback) const;
  /// A missing member yields an empty list.
  [[nodiscard]] Expected<std::vector<std::string>> StringArray(std::string_view key) const;

  /// Fails on the first member not in `known`, suggesting the closest known name.
  [[nodiscard]] Expected<void> RejectUnknownKeys(std::span<const std::string_view> known) const;

  /// The JSON pointer of a member of this object.
  [[nodiscard]] std::string PointerTo(std::string_view key) const;

 private:
  [[nodiscard]] const Json* Find(std::string_view key) const;
  [[nodiscard]] Unexpected<Error> TypeError(std::string_view key, std::string_view expected,
                                            const Json& actual) const;

  const Json* object_;  // never null
  std::string pointer_;
};

}  // namespace dsb
