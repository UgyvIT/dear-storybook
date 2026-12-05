#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "panels/docs_model.h"
#include "panels/thumbnail_cache.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// Draws a card for each of `stories` from the cursor, in rows that fill `width`: a thumbnail of
/// the story in `mode` (a placeholder while it renders, see ThumbnailCache) above its name,
/// with the story id as tooltip. The card of `current` sits on the selection colour. Returns
/// the id of the card clicked or pressed with the keyboard in this frame.
[[nodiscard]] std::optional<std::string> StoryGallery(const Tokens& tokens,
                                                      std::span<const GalleryStory> stories,
                                                      std::string_view current,
                                                      const std::string& mode,
                                                      ThumbnailCache& thumbnails, float width);

/// The longest side, in pixels, the gallery asks thumbnails to be rendered at.
[[nodiscard]] int ThumbnailSide(const Tokens& tokens) noexcept;

}  // namespace dsb::app_ui
