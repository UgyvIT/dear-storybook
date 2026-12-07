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

void CanvasTexture::Update(const Image& image, std::uint64_t version) {
  FreeRetired();
  if (image.Empty() || (current_ && version != 0 && version == version_)) {
    return;
  }
  if (!current_ || current_->Width != image.Width() || current_->Height != image.Height()) {
    Replace(image.Width(), image.Height());
  }
  version_ = version;
  const std::span<const std::uint8_t> bytes = image.Bytes();
  std::memcpy(current_->GetPixels(), bytes.data(), bytes.size());
  // A texture the backend has not created yet is uploaded whole anyway.
  if (current_->Status != ImTextureStatus_WantCreate) {
    ImTextureDataQueueUpload(current_.get(), 0, 0, image.Width(), image.Height());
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
