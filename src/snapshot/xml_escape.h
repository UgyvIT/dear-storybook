#pragma once

#include <string>
#include <string_view>

namespace dsb::snapshot {

/// Escapes text for XML (and HTML) character data. '&', '<', '>', '"' and '\'' become
/// references, so the result is also safe inside quoted attributes, and so does a carriage
/// return, which parsers would otherwise fold into a newline; tab and newline stay as they are.
/// Everything XML 1.0 forbids becomes U+FFFD: malformed UTF-8, the
/// other C0 control characters, and the non-characters U+FFFE and U+FFFF. Report text comes
/// from stories and their logs, so it cannot be trusted to be well-formed.
[[nodiscard]] std::string EscapeXmlText(std::string_view text);

/// EscapeXmlText for attribute values: tab and newline also become character references, which
/// XML attribute normalization would otherwise turn into spaces.
[[nodiscard]] std::string EscapeXmlAttribute(std::string_view text);

}  // namespace dsb::snapshot
