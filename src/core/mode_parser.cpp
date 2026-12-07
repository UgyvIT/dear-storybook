#include "dsb/core/mode_parser.h"

#include <format>
#include <map>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/strings.h"

#include "mode_tokens.h"

namespace dsb {

Expected<Mode> ParseMode(std::string_view text, const ModeSpace& space, const Mode& base) {
  Mode mode = base;
  std::map<detail::ModeAxis, std::string> claimed;  // axis -> the token that set it
  for (const std::string_view part : Split(text, ',')) {
    const std::string_view text_token = Trim(part);
    if (text_token.empty()) {
      continue;
    }
    Expected<detail::ModeToken> token = detail::ReadModeToken(text_token, space);
    if (!token) {
      return Unexpected(std::move(token).error());
    }
    // One mode string describes one mode: an axis set twice is a mistake, not an override.
    const auto [previous, inserted] = claimed.try_emplace(token->axis, token->text);
    if (!inserted) {
      return MakeError(
          ErrorCode::kInvalidArgument,
          std::format("'{}' sets the {} again (after '{}'); one mode string is one "
                      "mode, use a mode matrix for several",
                      token->text, detail::ModeAxisName(token->axis), previous->second),
          token->text);
    }
    detail::ApplyModeToken(*token, mode);
  }
  if (auto valid = ValidateMode(mode, space); !valid) {
    return Unexpected(std::move(valid).error());
  }
  return mode;
}

Expected<Mode> ParseMode(std::string_view text, const ModeSpace& space) {
  return ParseMode(text, space, DefaultMode(space));
}

}  // namespace dsb
