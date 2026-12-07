// The settings files as entries of the page's localStorage, in the browser (Emscripten). One
// call of setItem replaces an entry whole, which is as atomic as a renamed file.

#include <cstdlib>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include <emscripten/em_js.h>

#include "settings_storage.h"

// The JavaScript side. Both return 0 on success; reading hands over a malloc'd copy of the
// entry, or null when there is none. Neither clang-format nor clang-tidy can read JavaScript.
EM_JS_DEPS(dsb_settings_storage, "$UTF8ToString,$stringToNewUTF8");

// clang-format off
// NOLINTBEGIN
EM_JS(int, dsb_read_stored_text, (const char* key, char** text), {
  try {
    const value = localStorage.getItem("dearstorybook:" + UTF8ToString(key));
    HEAPU32[text >> 2] = value == null ? 0 : stringToNewUTF8(value);
    return 0;
  } catch (error) {
    console.warn("DearStorybook could not read localStorage:", error);
    return 1;
  }
});

EM_JS(int, dsb_store_text, (const char* key, const char* text), {
  try {
    localStorage.setItem("dearstorybook:" + UTF8ToString(key), UTF8ToString(text));
    return 0;
  } catch (error) {
    console.warn("DearStorybook could not write localStorage:", error);
    return 1;
  }
});
// NOLINTEND
// clang-format on

namespace dsb::app_ui {

std::optional<std::string> ReadStoredText(const std::filesystem::path& path,
                                          std::vector<std::string>* warnings) {
  char* raw = nullptr;
  if (dsb_read_stored_text(path.generic_string().c_str(), &raw) != 0) {
    if (warnings != nullptr) {
      warnings->push_back("Could not read the settings: the browser's storage is unavailable");
    }
    return std::nullopt;
  }
  const std::unique_ptr<char, decltype(&std::free)> text(raw, &std::free);
  if (text == nullptr) {
    return std::nullopt;
  }
  return std::string(text.get());
}

Expected<void> StoreText(const std::filesystem::path& path, std::string_view text) {
  const std::string copy(text);  // NUL-terminated for the JavaScript side
  if (dsb_store_text(path.generic_string().c_str(), copy.c_str()) != 0) {
    return MakeError(ErrorCode::kIo,
                     std::format("Could not keep {} in the browser's storage (full or turned off)",
                                 path.filename().generic_string()));
  }
  return {};
}

}  // namespace dsb::app_ui
