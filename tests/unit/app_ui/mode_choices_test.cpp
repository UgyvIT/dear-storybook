#include "mode_choices.h"

#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/core/mode.h"

namespace dsb::app_ui {
namespace {

// The choice of `axis`, copied, as the choices are usually a temporary; the test fails when
// there is none.
ModeChoice ChoiceFor(const std::vector<ModeChoice>& choices, ModeAxis axis) {
  for (const ModeChoice& choice : choices) {
    if (choice.axis == axis) {
      return choice;
    }
  }
  ADD_FAILURE() << "no choice for " << ModeAxisId(axis);
  return {};
}

TEST(ModeChoices, OffersTheAxesWithMoreThanOneValueInTheToolbarsOrder) {
  const std::vector<ModeChoice> choices = ModeChoices(ModeSpace{}, Mode{});
  std::vector<ModeAxis> axes;
  axes.reserve(choices.size());
  for (const ModeChoice& choice : choices) {
    axes.push_back(choice.axis);
  }
  // The default space has one accent and one locale: nothing to pick there.
  EXPECT_EQ(axes, (std::vector<ModeAxis>{ModeAxis::kTheme, ModeAxis::kDensity, ModeAxis::kScale,
                                         ModeAxis::kViewport}));
  const ModeChoice viewport = ChoiceFor(choices, ModeAxis::kViewport);
  EXPECT_EQ(viewport.names.front(), "auto");
  EXPECT_EQ(viewport.selected, 0);
}

// The default space lists one accent and one locale, which the toolbar does not offer: a host
// with several of each does.
TEST(PickModeValue, SetsEveryListedValueOfEveryAxis) {
  ModeSpace space;
  space.accents = {"default", "violet"};
  space.locales = {"en", "de"};
  const std::vector<ModeChoice> choices = ModeChoices(space, Mode{});
  ASSERT_EQ(choices.size(), 6U);  // theme, accent, density, locale, scale, viewport
  for (const ModeChoice& offered : choices) {
    for (std::size_t index = 0; index < offered.names.size(); ++index) {
      Mode mode;
      PickModeValue(space, offered.axis, static_cast<int>(index), mode);
      const ModeChoice shown = ChoiceFor(ModeChoices(space, mode), offered.axis);
      EXPECT_EQ(shown.names, offered.names) << offered.names[index];
      EXPECT_EQ(shown.selected, static_cast<int>(index)) << offered.names[index];
    }
  }
}

TEST(ModeChoices, ShowsAScaleOfTheModesOwnAfterTheListedOnes) {
  const ModeSpace space;
  Mode mode;
  mode.scale_percent = 175;
  const ModeChoice scale = ChoiceFor(ModeChoices(space, mode), ModeAxis::kScale);
  ASSERT_EQ(scale.names.size(), space.scales.size() + 1);
  EXPECT_EQ(scale.names.back(), "175%");
  EXPECT_EQ(scale.selected, static_cast<int>(space.scales.size()));

  PickModeValue(space, ModeAxis::kScale, scale.selected, mode);
  EXPECT_EQ(mode.scale_percent, 175) << "its own value keeps it";
  PickModeValue(space, ModeAxis::kScale, 0, mode);
  EXPECT_EQ(mode.scale_percent, 100) << "the first listed value is a change";
}

TEST(ModeChoices, ShowsAViewportSizeOfTheModesOwnSoThatAutoCanBePicked) {
  const ModeSpace space;
  Mode mode;
  mode.viewport = Viewport{.width = 800, .height = 600};
  const ModeChoice viewport = ChoiceFor(ModeChoices(space, mode), ModeAxis::kViewport);
  EXPECT_EQ(viewport.names.back(), "800x600");
  EXPECT_EQ(viewport.selected, static_cast<int>(viewport.names.size()) - 1);

  PickModeValue(space, ModeAxis::kViewport, viewport.selected, mode);
  EXPECT_EQ(mode.viewport, (Viewport{.width = 800, .height = 600}));
  PickModeValue(space, ModeAxis::kViewport, 0, mode);
  EXPECT_TRUE(mode.viewport.IsAuto());
}

TEST(ModeChoices, OffersTheOneListedValueBesideAnotherTheModeHas) {
  ModeSpace space;
  space.locales = {"en"};
  Mode mode;
  mode.locale = "hu";  // saved before the host dropped it
  const ModeChoice locale = ChoiceFor(ModeChoices(space, mode), ModeAxis::kLocale);
  EXPECT_EQ(locale.names, (std::vector<std::string>{"en", "hu"}));
  EXPECT_EQ(locale.selected, 1);
}

}  // namespace
}  // namespace dsb::app_ui
