#include "dsb/base/slug.h"

#include "dsb/base/utf8.h"

#include "transliteration.h"

namespace dsb {
namespace {

constexpr bool IsAsciiAlnum(char32_t c) noexcept {
  return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') || (c >= U'0' && c <= U'9');
}

constexpr bool IsApostrophe(char32_t c) noexcept {
  return c == U'\'' || c == U'’';
}

constexpr char LowerAscii(char32_t c) noexcept {
  return static_cast<char>((c >= U'A' && c <= U'Z') ? c - U'A' + U'a' : c);
}

// Accumulates slug text and collapses separator runs into a single, never-leading dash.
class SlugBuilder {
 public:
  void Append(std::string_view ascii) {
    if (pending_separator_) {
      slug_.push_back('-');
      pending_separator_ = false;
    }
    slug_ += ascii;
  }
  void Separate() { pending_separator_ = !slug_.empty(); }

  std::string Finish() && { return slug_.empty() ? std::string("x") : std::move(slug_); }

 private:
  std::string slug_;
  bool pending_separator_ = false;
};

}  // namespace

std::string Slugify(std::string_view utf8_text) {
  SlugBuilder builder;
  for (const char32_t c : utf8::Decode(utf8_text)) {
    if (IsAsciiAlnum(c)) {
      const char lower = LowerAscii(c);
      builder.Append(std::string_view(&lower, 1));
    } else if (IsApostrophe(c)) {
      continue;
    } else if (const std::string_view ascii = detail::TransliterateLower(c); !ascii.empty()) {
      builder.Append(ascii);
    } else {
      builder.Separate();
    }
  }
  return std::move(builder).Finish();
}

std::string MakeComponentId(std::string_view component_title) {
  return Slugify(component_title);
}

std::string MakeStoryId(std::string_view component_title, std::string_view story_name) {
  return MakeComponentId(component_title) + "--" + Slugify(story_name);
}

}  // namespace dsb
