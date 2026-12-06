#pragma once

// The texture side of the ImGui backend protocol: ImGui asks for textures to be created,
// updated and destroyed; the software renderer reads their pixels in place, so creating one is
// just handing out an id.

#include <cstdint>
#include <optional>
#include <unordered_map>

#include <imgui.h>

#include "sampler.h"

namespace dsb::render {

class TextureRegistry {
 public:
  /// Handles every pending request in `textures` (ImDrawData::Textures, may be null): creation
  /// and updates are acknowledged with a fresh id, destruction once the texture is unused.
  void Process(ImVector<ImTextureData*>* textures);

  /// The pixels of a texture this registry acknowledged; std::nullopt for unknown or stale ids.
  [[nodiscard]] std::optional<TextureView> Find(ImTextureID id) const;

  /// Destroys the acknowledged textures no other context shares (backend shutdown), then
  /// forgets every texture.
  void DestroyAll(ImVector<ImTextureData*>& textures);

  [[nodiscard]] std::size_t Size() const noexcept { return textures_.size(); }

  /// Counts the requests handled: creations, updates and destructions. While it stays the same,
  /// every texture this registry knows holds the same pixels.
  [[nodiscard]] std::uint64_t Generation() const noexcept { return generation_; }

 private:
  void Create(ImTextureData& texture);
  void Destroy(ImTextureData& texture);

  std::unordered_map<ImTextureID, ImTextureData*> textures_;
  ImTextureID next_id_ = 1;  // sequential, so ids are the same in every run
  std::uint64_t generation_ = 0;
};

}  // namespace dsb::render
