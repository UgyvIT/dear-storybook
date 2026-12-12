#pragma once

namespace dsb::app_platform {

/// Makes the C library read multibyte text as UTF-8 (LC_CTYPE only), as SDL expects of the text it
/// is given. SDL's X11 driver converts a window title to the legacy WM_NAME property through the C
/// locale, so in the "C" locale a program starts in, "—" arrived as "â€”". Takes the user's
/// locale from the environment when that is UTF-8, else C.UTF-8. Numbers and messages keep the
/// "C" conventions. Returns whether text is UTF-8 now; true where the platform needs nothing
/// (Windows takes wide strings, a browser UTF-8). Call before SDL_Init, on the main thread, before
/// others start.
bool UseUtf8TextLocale();

}  // namespace dsb::app_platform
