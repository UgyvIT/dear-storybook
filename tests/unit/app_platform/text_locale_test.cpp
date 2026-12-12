// UseUtf8TextLocale: a program that starts in the "C" locale reads text as UTF-8 afterwards, as
// SDL's X11 driver needs to set a window title with "—" in it; numbers keep the "C" conventions.

#include "text_locale.h"

#include <array>
#include <clocale>
#include <cstdio>
#include <cwchar>
#include <string>

#include <gtest/gtest.h>

namespace dsb::app_platform {
namespace {

#ifndef _WIN32

// Puts LC_CTYPE back as it was, for the tests after this one.
class TextLocaleTest : public ::testing::Test {
 protected:
  // NOLINTBEGIN(concurrency-mt-unsafe): the tests run on one thread
  void SetUp() override { saved_ = std::setlocale(LC_CTYPE, nullptr); }
  void TearDown() override { std::setlocale(LC_CTYPE, saved_.c_str()); }
  // NOLINTEND(concurrency-mt-unsafe)

 private:
  std::string saved_;
};

TEST_F(TextLocaleTest, TheCLocaleReadsAnEmDashAsUtf8Afterwards) {
  // NOLINTNEXTLINE(concurrency-mt-unsafe): the tests run on one thread
  const char* start = std::setlocale(LC_CTYPE, "C");
  ASSERT_NE(start, nullptr);
  ASSERT_TRUE(UseUtf8TextLocale());
  const std::string em_dash = "\xE2\x80\x94";
  std::mbstate_t state{};
  wchar_t decoded = 0;
  // NOLINTNEXTLINE(concurrency-mt-unsafe): with its own state, and the tests run on one thread
  EXPECT_EQ(std::mbrtowc(&decoded, em_dash.data(), em_dash.size(), &state), em_dash.size());
  EXPECT_EQ(static_cast<unsigned>(decoded), 0x2014U);
}

TEST_F(TextLocaleTest, NumbersKeepTheCConventions) {
  ASSERT_TRUE(UseUtf8TextLocale());
  // NOLINTNEXTLINE(concurrency-mt-unsafe): the tests run on one thread
  EXPECT_STREQ(std::setlocale(LC_NUMERIC, nullptr), "C");
  std::array<char, 16> text{};
  (void)std::snprintf(text.data(), text.size(), "%.1f", 1.5);
  EXPECT_STREQ(text.data(), "1.5");
}

#endif

}  // namespace
}  // namespace dsb::app_platform
