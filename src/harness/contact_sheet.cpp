#include "dsb/harness/contact_sheet.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/harness/default_host_adapter.h"

#include "background.h"
#include "contact_sheet_layout.h"
#include "imgui_assert_trap.h"
#include "story_context.h"

namespace dsb::harness {
namespace {

constexpr int kCheckerSize = 8;

// A window only to draw into. ImGui flags are plain ints, hence the casts.
constexpr auto kSheetWindowFlags =
    static_cast<ImGuiWindowFlags>(static_cast<unsigned>(ImGuiWindowFlags_NoDecoration)
                                  | static_cast<unsigned>(ImGuiWindowFlags_NoBackground)
                                  | static_cast<unsigned>(ImGuiWindowFlags_NoSavedSettings)
                                  | static_cast<unsigned>(ImGuiWindowFlags_NoInputs));

// The workbench's canvas.checker tokens.
struct CheckerColours {
  ImU32 even;
  ImU32 odd;
};

CheckerColours Checker(std::string_view theme) {
  if (theme == "light") {
    return {.even = IM_COL32(0xFF, 0xFF, 0xFF, 0xFF), .odd = IM_COL32(0xEF, 0xEF, 0xEF, 0xFF)};
  }
  return {.even = IM_COL32(0x1C, 0x1C, 0x1C, 0xFF), .odd = IM_COL32(0x24, 0x24, 0x24, 0xFF)};
}

bool HasImage(const ContactSheetCell& cell) {
  return cell.image != nullptr && !cell.image->Empty();
}

bool HasTransparency(const Image& image) {
  return std::ranges::any_of(image.Pixels(), [](Rgba8 pixel) { return pixel.a < 255; });
}

ImVec2 Corner(int x, int y) {
  return {static_cast<float>(x), static_cast<float>(y)};
}

std::unique_ptr<ImTextureData> MakeTexture(const Image& image) {
  auto texture = std::make_unique<ImTextureData>();
  texture->Create(ImTextureFormat_RGBA32, image.Width(), image.Height());
  std::ranges::copy(image.Bytes(), texture->Pixels);
  return texture;
}

void DrawChecker(ImDrawList& draw, const Rect& box, CheckerColours colours) {
  for (int y = 0; y < box.height; y += kCheckerSize) {
    for (int x = 0; x < box.width; x += kCheckerSize) {
      const bool even = ((x + y) / kCheckerSize) % 2 == 0;
      draw.AddRectFilled(Corner(box.x + x, box.y + y),
                         Corner(box.x + std::min(x + kCheckerSize, box.width),
                                box.y + std::min(y + kCheckerSize, box.height)),
                         even ? colours.even : colours.odd);
    }
  }
}

// A 1 px frame just outside `box`, which keeps the image's own pixels untouched.
void DrawFrame(ImDrawList& draw, const Rect& box) {
  draw.AddRect(Corner(box.x - 1, box.y - 1), Corner(box.Right() + 1, box.Bottom() + 1),
               ImGui::GetColorU32(ImGuiCol_Border));
}

void DrawPlaceholder(ImDrawList& draw, const Rect& box) {
  DrawFrame(draw, box);
  constexpr const char* kText = "No image";
  const ImVec2 size = ImGui::CalcTextSize(kText);
  const ImVec2 centre(static_cast<float>(box.x) + (static_cast<float>(box.width) - size.x) * 0.5F,
                      static_cast<float>(box.y) + (static_cast<float>(box.height) - size.y) * 0.5F);
  draw.AddText(ImVec2(std::floor(centre.x), std::floor(centre.y)),
               ImGui::GetColorU32(ImGuiCol_TextDisabled), kText);
}

void DrawCaption(ImDrawList& draw, const Rect& box, const std::string& caption) {
  const ImVec2 min = Corner(box.x, box.y);
  const ImVec2 max = Corner(box.Right(), box.Bottom());
  ImGui::RenderTextEllipsis(&draw, min, max, max.x, caption.c_str(),
                            caption.c_str() + caption.size(), nullptr);
}

// Draws the cells of one sheet into the current context's window draw list.
class SheetPainter {
 public:
  SheetPainter(std::span<const ContactSheetCell> cells, const ContactSheetOptions& options,
               const SheetLayout& layout, std::span<const std::unique_ptr<ImTextureData>> textures)
      : cells_(cells), options_(&options), layout_(&layout), textures_(textures) {}

  void Paint() const {
    ImGui::SetNextWindowPos(ImVec2(0.0F, 0.0F));
    ImGui::SetNextWindowSize(Corner(layout_->width, layout_->height));
    ImGui::Begin("##dsb_contact_sheet", nullptr, kSheetWindowFlags);
    ImDrawList& draw = *ImGui::GetWindowDrawList();
    if (!options_->title.empty()) {
      // Shortened as a caption is: the cells set the sheet's width, not the title.
      ImGui::PushFont(DefaultHostAdapter::Font(DefaultFont::kStrong), 0.0F);
      DrawCaption(draw,
                  {.x = kSheetPadding,
                   .y = kSheetPadding,
                   .width = layout_->width - (2 * kSheetPadding),
                   .height = layout_->title_height - kTitleGap},
                  options_->title);
      ImGui::PopFont();
    }
    for (std::size_t i = 0; i < cells_.size(); ++i) {
      PaintCell(draw, static_cast<int>(i));
    }
    ImGui::End();
  }

 private:
  void PaintCell(ImDrawList& draw, int index) const {
    const auto i = static_cast<std::size_t>(index);
    const ContactSheetCell& cell = cells_[i];
    DrawCaption(draw, layout_->CaptionBox(index), cell.caption);
    const Rect cell_box = layout_->ImageBox(index);
    if (!HasImage(cell)) {
      DrawPlaceholder(draw, cell_box);
      return;
    }
    const Rect box{.x = cell_box.x,
                   .y = cell_box.y,
                   .width = cell.image->Width(),
                   .height = cell.image->Height()};
    if (HasTransparency(*cell.image)) {
      DrawChecker(draw, box, Checker(options_->theme));
    }
    draw.AddImage(textures_[i]->GetTexRef(), Corner(box.x, box.y),
                  Corner(box.Right(), box.Bottom()));
    DrawFrame(draw, box);
  }

  std::span<const ContactSheetCell> cells_;
  const ContactSheetOptions* options_;
  const SheetLayout* layout_;
  std::span<const std::unique_ptr<ImTextureData>> textures_;
};

Error SheetError(std::string message) {
  return {.code = ErrorCode::kInvalidArgument, .message = std::move(message)};
}

// The cells' images as textures of the current context, by cell; null for placeholders. The
// caller keeps them alive until the context is gone.
std::vector<std::unique_ptr<ImTextureData>> RegisterTextures(
    std::span<const ContactSheetCell> cells) {
  std::vector<std::unique_ptr<ImTextureData>> textures(cells.size());
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (HasImage(cells[i])) {
      textures[i] = MakeTexture(*cells[i].image);
      ImGui::RegisterUserTexture(textures[i].get());
    }
  }
  return textures;
}

// Draws a sheet in an ImGui context of its own.
class SheetDrawing {
 public:
  SheetDrawing(std::span<const ContactSheetCell> cells, const ContactSheetOptions& options)
      : cells_(cells), options_(&options) {}

  [[nodiscard]] Expected<Image> Draw() {
    std::vector<Rect> sizes;
    for (const ContactSheetCell& cell : cells_) {
      sizes.push_back(HasImage(cell) ? cell.image->Bounds() : Rect{});
    }
    const Expected<void> drawn = RunTrapped(logs_, [&] { DrawInContext(sizes); });
    if (!drawn) {
      return Unexpected(drawn.error());
    }
    if (refused_) {
      return Unexpected(std::move(*refused_));
    }
    return std::move(sheet_);
  }

 private:
  // One frame bakes the glyphs and uploads the images, the second draws the sheet.
  void DrawInContext(std::span<const Rect> sizes) {
    context_.emplace(logs_, adapter_, Mode{.theme = options_->theme});
    const CurrentContextGuard active = context_->Activate();
    const auto line_height = static_cast<int>(std::lround(ImGui::GetStyle().FontSizeBase));
    const SheetLayout layout =
        LayOutSheet(sizes, options_->columns, line_height, !options_->title.empty());
    if (layout.width > kMaxImageExtent || layout.height > kMaxImageExtent) {
      refused_ = SheetError(std::format("The contact sheet would be {} x {} pixels, more than {}",
                                        layout.width, layout.height, kMaxImageExtent));
      return;
    }
    textures_ = RegisterTextures(cells_);
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = Corner(layout.width, layout.height);
    io.DeltaTime = 1.0F / 60.0F;
    Image no_target;  // rendering into it only acknowledges texture requests
    for (const bool last : {false, true}) {
      ImGui::NewFrame();
      SheetPainter(cells_, *options_, layout, textures_).Paint();
      ImGui::Render();
      if (last) {
        sheet_ = Image(layout.width, layout.height,
                       BackgroundColour("sunken", adapter_, ImGui::GetStyle()));
      }
      context_->Renderer().Render(*ImGui::GetDrawData(), last ? sheet_ : no_target);
    }
  }

  std::span<const ContactSheetCell> cells_;
  const ContactSheetOptions* options_;
  LogCapture logs_;
  DefaultHostAdapter adapter_;
  std::vector<std::unique_ptr<ImTextureData>> textures_;  // declared first: outlives the context
  std::optional<StoryContext> context_;
  std::optional<Error> refused_;
  Image sheet_;
};

}  // namespace

Expected<Image> ComposeContactSheet(std::span<const ContactSheetCell> cells,
                                    const ContactSheetOptions& options) {
  if (cells.empty()) {
    return Unexpected(SheetError("A contact sheet needs at least one cell"));
  }
  if (options.columns < 0) {
    return Unexpected(SheetError(std::format("Invalid column count {}", options.columns)));
  }
  const DefaultHostAdapter adapter;
  if (Expected<void> valid = ValidateMode(Mode{.theme = options.theme}, adapter.Modes()); !valid) {
    return Unexpected(std::move(valid).error());
  }
  return SheetDrawing(cells, options).Draw();
}

}  // namespace dsb::harness
