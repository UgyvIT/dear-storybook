#include "text_locale.h"

#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
#include <clocale>
#include <cstring>

#include <langinfo.h>
#endif

namespace dsb::app_platform {

#if defined(_WIN32) || defined(__EMSCRIPTEN__)

bool UseUtf8TextLocale() {
  return true;
}

#else

namespace {

bool TextIsUtf8() {
  // NOLINTNEXTLINE(concurrency-mt-unsafe): on the main thread before others start, see the header
  const char* codeset = nl_langinfo(CODESET);
  return codeset != nullptr && std::strcmp(codeset, "UTF-8") == 0;
}

}  // namespace

bool UseUtf8TextLocale() {
  if (TextIsUtf8()) {
    return true;
  }
  // NOLINTBEGIN(concurrency-mt-unsafe): on the main thread before others start, see the header
  if (std::setlocale(LC_CTYPE, "") != nullptr && TextIsUtf8()) {
    return true;
  }
  const bool set = std::setlocale(LC_CTYPE, "C.UTF-8") != nullptr;
  // NOLINTEND(concurrency-mt-unsafe)
  return set && TextIsUtf8();
}

#endif

}  // namespace dsb::app_platform
