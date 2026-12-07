#include "dsb/base/slug.h"

#include <string>

#include <gtest/gtest.h>

namespace dsb {
namespace {

TEST(Slugify, TransliteratesHungarianAccents) {
  EXPECT_EQ(Slugify("Kijelzők/Állapotcímke"), "kijelzok-allapotcimke");
  EXPECT_EQ(Slugify("Árvíztűrő tükörfúrógép"), "arvizturo-tukorfurogep");
  EXPECT_EQ(Slugify("ŐŰ őű"), "ou-ou");
}

TEST(Slugify, TransliteratesOtherEuropeanLetters) {
  EXPECT_EQ(Slugify("Straße"), "strasse");
  EXPECT_EQ(Slugify("Łódź"), "lodz");
  EXPECT_EQ(Slugify("Æther Œuvre"), "aether-oeuvre");
  EXPECT_EQ(Slugify("Șțefan"), "stefan");
  EXPECT_EQ(Slugify("Þór"), "thor");
}

TEST(Slugify, TransliteratesCyrillic) {
  EXPECT_EQ(Slugify("Кнопка"), "knopka");
  EXPECT_EQ(Slugify("Щёлк"), "shchyolk");
  EXPECT_EQ(Slugify("Мальчик"), "malchik");  // the signs are silent: no word break
  EXPECT_EQ(Slugify("Объект"), "obekt");
}

TEST(Slugify, CollapsesSeparatorRunsAndTrimsEnds) {
  EXPECT_EQ(Slugify("  Display // Status   badge!! "), "display-status-badge");
  EXPECT_EQ(Slugify("--a--b--"), "a-b");
}

TEST(Slugify, KeepsDigitsAndLowerCasesAscii) {
  EXPECT_EQ(Slugify("Size 1366x768"), "size-1366x768");
  EXPECT_EQ(Slugify("3×4 Grid"), "3x4-grid");
  EXPECT_EQ(Slugify("HTTP Error 404"), "http-error-404");
}

TEST(Slugify, DropsApostrophesWithoutSeparating) {
  EXPECT_EQ(Slugify("Don't panic"), "dont-panic");
  EXPECT_EQ(Slugify("It’s fine"), "its-fine");
}

TEST(Slugify, TreatsUnmappableScriptsAsSeparators) {
  EXPECT_EQ(Slugify("Badge 徽章 v2"), "badge-v2");
  EXPECT_EQ(Slugify("😀 smile"), "smile");
}

TEST(Slugify, FallsBackToXForEmptyResults) {
  EXPECT_EQ(Slugify(""), "x");
  EXPECT_EQ(Slugify("!!!"), "x");
  EXPECT_EQ(Slugify("徽章"), "x");
}

TEST(Slugify, NeverContainsDoubleDash) {
  for (const char* title : {"a - b", "a / / b", "a\t\nb", "a—b", "a---b"}) {
    EXPECT_EQ(Slugify(title).find("--"), std::string::npos) << title;
  }
}

TEST(MakeStoryId, JoinsComponentAndStoryWithDoubleDash) {
  EXPECT_EQ(MakeStoryId("Kijelzők/Állapotcímke", "Hosszú szöveg levágva"),
            "kijelzok-allapotcimke--hosszu-szoveg-levagva");
  EXPECT_EQ(MakeStoryId("Display/Status badge", "Default"), "display-status-badge--default");
}

TEST(MakeComponentId, IsTheSlugOfTheTitle) {
  EXPECT_EQ(MakeComponentId("Inputs/Text field"), "inputs-text-field");
}

}  // namespace
}  // namespace dsb
