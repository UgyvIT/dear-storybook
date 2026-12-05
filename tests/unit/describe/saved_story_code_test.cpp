#include "dsb/describe/saved_story_code.h"

#include <array>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/describe/reflector.h"

#include "support/golden.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using sample::BadgeProps;
using sample::TableProps;
using sample::Tone;

constexpr SavedStory kWaiting{.component = "Display/Status badge",
                              .from = "Long text",
                              .name = "Waiting for truck",
                              .props_type = "sample::BadgeProps"};

template <class Props>
Expected<std::string> Code(Props& args, const SavedStory& story = kWaiting) {
  Props defaults{};
  return BuildSavedStoryCode(story, Reflect(args), Reflect(defaults));
}

// The code; the test fails if it could not be built.
template <class Props>
std::string CodeOf(Props& args, const SavedStory& story = kWaiting) {
  const Expected<std::string> code = Code(args, story);
  if (!code) {
    ADD_FAILURE() << code.error().ToString();
    return "";
  }
  return *code;
}

// The code for unchanged BadgeProps whose type is spelled `props_type`.
Expected<std::string> CodeFor(std::string_view props_type) {
  SavedStory story = kWaiting;
  story.props_type = props_type;
  BadgeProps args;
  return Code(args, story);
}

TEST(SavedStoryMarker, NamesTheStoryId) {
  EXPECT_EQ(SavedStoryMarker("badge--plain"), "// dsb:saved-story badge--plain");
}

TEST(BuildSavedStoryCode, MatchesTheReviewedGolden) {
  BadgeProps args;
  args.text = "Waiting for truck";
  args.tone = Tone::Warning;
  EXPECT_TRUE(testing::MatchesGolden("snippets/saved_story.inc", CodeOf(args)));
}

TEST(BuildSavedStoryCode, LeavesTheArgsOutWhenNothingDiffersFromTheDefaults) {
  BadgeProps args;
  SavedStory story = kWaiting;
  story.name = "Plain";
  EXPECT_EQ(CodeOf(args, story),
            "// dsb:saved-story display-status-badge--plain\n"
            "namespace sample {\n"
            "static const dsb::ExtraStories<BadgeProps> kSavedDisplayStatusBadgePlain{\n"
            "    .component = \"Display/Status badge\",\n"
            "    .from = \"Long text\",\n"
            "    .stories = {{.name = \"Plain\"}},\n"
            "};\n"
            "}  // namespace sample\n");
}

TEST(BuildSavedStoryCode, DeclaresSpanArraysInsideTheArgsBeforeTheAssignment) {
  TableProps args;
  static constexpr std::array<std::string_view, 1> kTags{"new"};
  args.tags = kTags;
  SavedStory story = kWaiting;
  story.component = "Data/Table";
  story.from = "Default";
  story.name = "Tagged";
  story.props_type = "sample::TableProps";
  EXPECT_EQ(CodeOf(args, story),
            "// dsb:saved-story data-table--tagged\n"
            "namespace sample {\n"
            "static const dsb::ExtraStories<TableProps> kSavedDataTableTagged{\n"
            "    .component = \"Data/Table\",\n"
            "    .from = \"Default\",\n"
            "    .stories = {{.name = \"Tagged\",\n"
            "                 .args = [](TableProps& props) {\n"
            "                   static const std::string_view kTags[] = {\"new\"};\n"
            "                   props = {.tags = kTags};\n"
            "                 }}},\n"
            "};\n"
            "}  // namespace sample\n");
}

TEST(BuildSavedStoryCode, WrapsALongAssignmentOneDesignatorPerLine) {
  BadgeProps args;
  args.text = "A label long enough to push the assignment past the column limit";
  args.filled = false;
  const std::string code = CodeOf(args);
  EXPECT_NE(code.find("                   props = {\n"
                      "                       .text = \"A label long enough to push the "
                      "assignment past the column limit\",\n"
                      "                       .filled = false,\n"
                      "                   };\n"
                      "                 }}},\n"),
            std::string::npos)
      << code;
}

TEST(BuildSavedStoryCode, EscapesTheNamesAndKeepsUtf8) {
  BadgeProps args;
  const SavedStory story{.component = "Kijelzők/Állapotcímke",
                         .from = "Say \"hi\"",
                         .name = "Hosszú\tszöveg",
                         .props_type = "sample::BadgeProps"};
  const std::string code = CodeOf(args, story);
  EXPECT_NE(code.find("// dsb:saved-story kijelzok-allapotcimke--hosszu-szoveg\n"),
            std::string::npos);
  EXPECT_NE(code.find("kSavedKijelzokAllapotcimkeHosszuSzoveg{\n"), std::string::npos);
  EXPECT_NE(code.find(".component = \"Kijelzők/Állapotcímke\",\n"), std::string::npos);
  EXPECT_NE(code.find(".from = \"Say \\\"hi\\\"\",\n"), std::string::npos);
  EXPECT_NE(code.find(".name = \"Hosszú\\tszöveg\""), std::string::npos);
}

TEST(BuildSavedStoryCode, LeavesTypesOfTheGlobalNamespaceUnwrapped) {
  const std::string code = CodeFor("BadgeProps").value_or(std::string());
  EXPECT_TRUE(
      code.starts_with("// dsb:saved-story display-status-badge--waiting-for-truck\n"
                       "static const dsb::ExtraStories<BadgeProps> "))
      << code;
  EXPECT_TRUE(code.ends_with("};\n")) << code;
}

TEST(BuildSavedStoryCode, OpensNestedNamespacesAsOneDefinition) {
  const std::string code = CodeFor("demo::ui::BadgeProps").value_or(std::string());
  EXPECT_NE(code.find("\nnamespace demo::ui {\nstatic const dsb::ExtraStories<BadgeProps> "),
            std::string::npos)
      << code;
  EXPECT_TRUE(code.ends_with("};\n}  // namespace demo::ui\n")) << code;
}

TEST(BuildSavedStoryCode, ReopensAnonymousNamespacesOfEveryCompiler) {
  for (const std::string_view anonymous :
       {"{anonymous}", "(anonymous namespace)", "`anonymous namespace'"}) {
    const std::string code =
        CodeFor(std::string("a::b::") + std::string(anonymous) + "::c::BadgeProps")
            .value_or(std::string());
    EXPECT_NE(code.find("\nnamespace a::b {\nnamespace {\nnamespace c {\nstatic const "),
              std::string::npos)
        << anonymous << "\n"
        << code;
    EXPECT_TRUE(code.ends_with("};\n}  // namespace c\n}  // namespace\n}  // namespace a::b\n"))
        << anonymous << "\n"
        << code;
  }
}

TEST(BuildSavedStoryCode, RefusesPropsThatCannotBeNamedFromANamespace) {
  for (const std::string_view props_type :
       {"", "sample::Box<int>", "sample::Box<int>::Props", "sample::Make()::LocalProps",
        "(anonymous namespace)::(lambda at story.cpp:3:4)::Props", "sample::<unnamed struct>",
        "sample::1Props"}) {
    const Expected<std::string> code = CodeFor(props_type);
    ASSERT_FALSE(code) << props_type;
    EXPECT_EQ(code.error().code, ErrorCode::kUnsupported) << props_type;
    EXPECT_EQ(code.error().context, props_type);
    EXPECT_NE(code.error().message.find("Cannot write code for props of type"), std::string::npos);
  }
}

}  // namespace
}  // namespace dsb::describe
