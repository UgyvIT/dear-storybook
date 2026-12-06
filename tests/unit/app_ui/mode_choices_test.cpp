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

TEST(PickModeValue, SetsEveryListedValueOfEveryAxis) {
  const ModeSpace space;
  for (const ModeChoice& offered : ModeChoices(space, Mode{})) {
    for (std::size_t index = 0; index < offered.names.size(); ++index) {
      Mode mode;
      PickModeValue(space, offered.axis, static_cast<int>(index), mode);
      const ModeChoice shown = ChoiceFor(ModeChoices(space, mode), offered.axis);
      EXPECT_EQ(shown.names, offered.names) << offered.names[index];
      EXPECT_EQ(shown.selected, static_cast<int>(index)) << offered.names[index];
    }
  }
}

}  // namespace
}  // namespace dsb::app_ui
