#include "canvas_texture.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <span>
#include <utility>

#include <imgui_internal.h>

namespace dsb::app_ui {
namespace {

// Unregisters `texture` and drops it from the backend's list at once. ImGui rebuilds that list
// only at the end of a frame, and a backend shut down before then would still walk it.
void Forget(ImTextureData* texture) {
  ImGui::UnregisterUserTexture(texture);
  ImGui::GetPlatformIO().Textures.find_erase(texture);
}

}  // namespace

CanvasTexture::~CanvasTexture() {
  Release();
}

void CanvasTexture::Update(const Image& image, std::uint64_t version,
                           harness::CaptureChange change) {
  FreeRetired();
  if (image.Empty() || (current_ && version != 0 && version == version_)) {
    return;
  }
  Rect rect = image.Bounds();
  if (!current_ || current_->Width != image.Width() || current_->Height != image.Height()) {
    Replace(image.Width(), image.Height());
  } else if (version_ != 0 && change.since == version_) {
    rect = Intersect(change.rect, rect);  // the rest is the picture shown
  }
  version_ = version;
  if (!rect.Empty()) {
    Copy(image, rect);
  }
}

void CanvasTexture::Copy(const Image& image, const Rect& rect) {
  constexpr std::size_t kPixel = 4;  // RGBA32, as Image
  const std::span<const std::uint8_t> bytes = image.Bytes();
  auto* pixels = static_cast<std::uint8_t*>(current_->GetPixels());
  const auto stride = static_cast<std::size_t>(image.Width()) * kPixel;
  const auto row = static_cast<std::size_t>(rect.width) * kPixel;
  for (int y = rect.y; y < rect.Bottom(); ++y) {
    const std::size_t at =
        (static_cast<std::size_t>(y) * stride) + (static_cast<std::size_t>(rect.x) * kPixel);
    std::memcpy(pixels + at, bytes.subspan(at, row).data(), row);
  }
  // A texture the backend has not created yet is uploaded whole anyway.
  if (current_->Status != ImTextureStatus_WantCreate) {
    ImTextureDataQueueUpload(current_.get(), rect.x, rect.y, rect.width, rect.height);
  }
}

ImTextureRef CanvasTexture::Ref() const noexcept {
  return current_ ? current_->GetTexRef() : ImTextureRef();
}

ImVec2 CanvasTexture::Size() const noexcept {
  if (!current_) {
    return {};
  }
  return {static_cast<float>(current_->Width), static_cast<float>(current_->Height)};
}

void CanvasTexture::Release() {
  // Only the context the textures were registered in may forget them; once it is gone there
  // is nothing left to tell.
  if (context_ != nullptr && ImGui::GetCurrentContext() == context_) {
    if (current_) {
      Forget(current_.get());
    }
    for (const std::unique_ptr<ImTextureData>& texture : retired_) {
      Forget(texture.get());
    }
  }
  current_.reset();
  retired_.clear();
  context_ = nullptr;
  version_ = 0;
}

void CanvasTexture::Retire() {
  if (current_) {
    current_->WantDestroyNextFrame = true;
    retired_.push_back(std::move(current_));
  }
  version_ = 0;
}

bool CanvasTexture::Retired() {
  FreeRetired();
  return !current_ && retired_.empty();
}

void CanvasTexture::Replace(int width, int height) {
  Retire();
  context_ = ImGui::GetCurrentContext();
  current_ = std::make_unique<ImTextureData>();
  current_->Create(ImTextureFormat_RGBA32, width, height);
  ImGui::RegisterUserTexture(current_.get());
}

void CanvasTexture::FreeRetired() {
  std::erase_if(retired_, [](const std::unique_ptr<ImTextureData>& texture) {
    if (texture->Status != ImTextureStatus_Destroyed) {
      return false;
    }
    Forget(texture.get());
    return true;
  });
}

}  // namespace dsb::app_ui
