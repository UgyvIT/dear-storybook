#include "markdown/md_parser.h"

#include <string_view>

#include <md4c.h>

#include "imgui_flags.h"
#include "markdown/md_builder.h"

namespace dsb::app_ui {
namespace {

// CommonMark with GitHub's tables, strikethrough and bare URLs as links; raw HTML stays text.
constexpr unsigned kDialect = static_cast<unsigned>(
    CombineFlags(MD_FLAG_TABLES, MD_FLAG_STRIKETHROUGH, MD_FLAG_PERMISSIVEURLAUTOLINKS,
                 MD_FLAG_PERMISSIVEWWWAUTOLINKS, MD_FLAG_NOHTMLBLOCKS, MD_FLAG_NOHTMLSPANS));

MdBuilder& Self(void* user_data) {
  return *static_cast<MdBuilder*>(user_data);
}

}  // namespace

MdDocument ParseMarkdown(std::string_view markdown) {
  MdBuilder builder;
  MD_PARSER parser{};
  parser.abi_version = 0;
  parser.flags = kDialect;
  parser.enter_block = [](MD_BLOCKTYPE type, void* detail, void* self) {
    Self(self).EnterBlock(type, detail);
    return 0;
  };
  parser.leave_block = [](MD_BLOCKTYPE type, void* /*detail*/, void* self) {
    Self(self).LeaveBlock(type);
    return 0;
  };
  parser.enter_span = [](MD_SPANTYPE type, void* detail, void* self) {
    Self(self).EnterSpan(type, detail);
    return 0;
  };
  parser.leave_span = [](MD_SPANTYPE type, void* /*detail*/, void* self) {
    Self(self).LeaveSpan(type);
    return 0;
  };
  parser.text = [](MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size, void* self) {
    Self(self).Text(type, std::string_view(text, size));
    return 0;
  };
  // md4c fails only when out of memory; what was built until then is still the best answer.
  static_cast<void>(
      md_parse(markdown.data(), static_cast<MD_SIZE>(markdown.size()), &parser, &builder));
  return builder.Take();
}

}  // namespace dsb::app_ui
