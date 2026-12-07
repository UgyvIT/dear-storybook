#include "texture_registry.h"

#include <optional>

namespace dsb::render {

void TextureRegistry::Process(ImVector<ImTextureData*>* textures) {
  if (textures == nullptr) {
    return;
  }
  for (ImTextureData* texture : *textures) {
    switch (texture->Status) {
      case ImTextureStatus_WantCreate:
        Create(*texture);
        break;
      case ImTextureStatus_WantUpdates:
        texture->SetStatus(ImTextureStatus_OK);  // pixels are read in place
        ++generation_;
        break;
      case ImTextureStatus_WantDestroy:
        if (texture->UnusedFrames > 0) {  // like the OpenGL backend: not while still in use
          Destroy(*texture);
        }
        break;
      default:
        break;
    }
  }
}

std::optional<TextureView> TextureRegistry::Find(ImTextureID id) const {
  const auto found = textures_.find(id);
  if (found == textures_.end()) {
    return std::nullopt;
  }
  const ImTextureData& texture = *found->second;
  TextureView view{.pixels = texture.Pixels,
                   .width = texture.Width,
                   .height = texture.Height,
                   .format = texture.Format == ImTextureFormat_Alpha8 ? TexelFormat::kAlpha8
                                                                      : TexelFormat::kRgba32};
  if (!view.Valid()) {
    return std::nullopt;
  }
  return view;
}

void TextureRegistry::DestroyAll(ImVector<ImTextureData*>& textures) {
  for (ImTextureData* texture : textures) {
    if (texture->RefCount == 1 && textures_.contains(texture->GetTexID())) {
      Destroy(*texture);
    }
  }
  textures_.clear();
}

void TextureRegistry::Create(ImTextureData& texture) {
  const ImTextureID id = next_id_++;
  textures_[id] = &texture;
  texture.SetTexID(id);
  texture.SetStatus(ImTextureStatus_OK);
  ++generation_;
}

void TextureRegistry::Destroy(ImTextureData& texture) {
  textures_.erase(texture.GetTexID());
  texture.SetTexID(ImTextureID_Invalid);
  texture.SetStatus(ImTextureStatus_Destroyed);
  ++generation_;
}

}  // namespace dsb::render
