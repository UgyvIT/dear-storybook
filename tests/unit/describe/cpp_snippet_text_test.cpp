// How snippets write text: as C++ string literals, escaped so that the text comes back as it was.

#include <string>

#include <gtest/gtest.h>

#include "dsb/describe/cpp_snippet.h"
#include "dsb/describe/reflector.h"

#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using sample::BadgeProps;

std::string Snippet(BadgeProps& current) {
  BadgeProps defaults{};
  return BuildCppSnippet(Reflect(current), Reflect(defaults));
}

// The line ends of text pasted from Windows too, and DEL, which is not printable either.
TEST(BuildCppSnippet, EscapesStringLiterals) {
  BadgeProps props;
  props.note =
      "say \"hi\"\\\r\n\t\x01"
      "1\x7F";
  EXPECT_EQ(Snippet(props),
            "Badge(\"##id\", {.note = \"say \\\"hi\\\"\\\\\\r\\n\\t\\0011\\177\"});\n");
}

// Bytes that are not UTF-8 keep their value without making the source file something else.
TEST(BuildCppSnippet, KeepsUtf8TextAndEscapesOtherBytes) {
  BadgeProps props;
  props.text = "Kijelző \xE9\xFF";
  EXPECT_EQ(Snippet(props), "Badge(\"##id\", {.text = \"Kijelző \\351\\377\"});\n");
}

}  // namespace
}  // namespace dsb::describe
