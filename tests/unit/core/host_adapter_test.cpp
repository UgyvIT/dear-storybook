#include "dsb/core/host_adapter.h"

#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace dsb {
namespace {

class FakeAdapter : public HostAdapter {
 public:
  void ApplyMode(const Mode& mode) override { last_theme = mode.theme; }
  void LoadFonts(float scale) override { font_scale = scale; }
  [[nodiscard]] ModeSpace Modes() const override {
    ModeSpace space;
    space.themes = {"dark", "light", "high-contrast"};
    return space;
  }

  std::string last_theme;   // NOLINT(misc-non-private-member-variables-in-classes)
  float font_scale = 0.0F;  // NOLINT(misc-non-private-member-variables-in-classes)
};

class OtherAdapter : public FakeAdapter {};

// Overrides only what it must, so that everything else is HostAdapter's own.
class MinimalAdapter : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
};

TEST(HostAdapter, HasHarmlessDefaults) {
  MinimalAdapter adapter;
  adapter.BeginFrame(1.0F / 60.0F);
  EXPECT_FALSE(adapter.BackgroundColor("surface").has_value());
  const ModeSpace modes = adapter.Modes();
  const ModeSpace defaults;
  EXPECT_EQ(modes.themes, defaults.themes);
  EXPECT_EQ(modes.accents, defaults.accents);
  EXPECT_EQ(modes.densities, defaults.densities);
  EXPECT_EQ(modes.locales, defaults.locales);
  EXPECT_EQ(modes.scales, defaults.scales);
  EXPECT_EQ(modes.backgrounds, defaults.backgrounds);
  EXPECT_EQ(modes.viewports.size(), defaults.viewports.size());
}

TEST(HostAdapterSlot, IsEmptyUntilSomethingRegisters) {
  const HostAdapterSlot slot;
  EXPECT_EQ(slot.Create(), nullptr);
  EXPECT_EQ(slot.Name(), "");
  EXPECT_TRUE(slot.Conflicts().empty());
}

TEST(HostAdapterSlot, CreatesAFreshAdapterEachTime) {
  HostAdapterSlot slot;
  slot.Register("fake",
                [] { return std::unique_ptr<HostAdapter>(std::make_unique<FakeAdapter>()); });
  const std::unique_ptr<HostAdapter> first = slot.Create();
  const std::unique_ptr<HostAdapter> second = slot.Create();
  ASSERT_NE(first, nullptr);
  EXPECT_NE(first.get(), second.get());
  EXPECT_EQ(first->Modes().themes.size(), 3U);
  EXPECT_EQ(slot.Name(), "fake");
}

TEST(HostAdapterSlot, KeepsTheFirstRegistrationAndRecordsConflicts) {
  HostAdapterSlot slot;
  slot.Register("first",
                [] { return std::unique_ptr<HostAdapter>(std::make_unique<FakeAdapter>()); });
  slot.Register("second",
                [] { return std::unique_ptr<HostAdapter>(std::make_unique<OtherAdapter>()); });
  EXPECT_EQ(slot.Name(), "first");
  EXPECT_EQ(slot.Conflicts(), (std::vector<std::string>{"second"}));
  EXPECT_EQ(dynamic_cast<OtherAdapter*>(slot.Create().get()), nullptr);
}

TEST(HostAdapterRegistrar, RegistersTheAdapterTypeGlobally) {
  // This test binary registers nothing else, so the registrar's adapter is the global one.
  const HostAdapterRegistrar<FakeAdapter> registrar;
  EXPECT_NE(CreateHostAdapter(), nullptr);
  EXPECT_NE(HostAdapterSlot::Global().Name().find("FakeAdapter"), std::string::npos);
}

}  // namespace
}  // namespace dsb
