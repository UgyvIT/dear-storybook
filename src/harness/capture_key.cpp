#include "capture_key.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <type_traits>
#include <vector>

#include <imgui.h>

namespace dsb::harness {
namespace {

// Appends the object representation of trivially copyable values. Only types without padding
// go in whole (ImDrawVert is 20 bytes of floats and a colour); structs are taken field by field.
// Equal bytes mean equal values; the converse can fail (0.0 and -0.0), which costs at most one
// needless rasterization.
class Writer {
 public:
  explicit Writer(std::vector<std::byte>& bytes) : bytes_(&bytes) {}

  template <class T>
  void Value(const T& value) {
    static_assert(std::is_trivially_copyable_v<T>);
    Raw(&value, sizeof(T));
  }

  template <class T>
  void Values(std::span<const T> values) {
    static_assert(std::is_trivially_copyable_v<T>);
    Value(values.size());
    Raw(values.data(), values.size_bytes());
  }

 private:
  void Raw(const void* data, std::size_t size) {
    const std::size_t at = bytes_->size();
    bytes_->resize(at + size);
    if (size > 0) {
      std::memcpy(&(*bytes_)[at], data, size);
    }
  }

  std::vector<std::byte>* bytes_;
};

static_assert(sizeof(ImDrawVert) == (4 * sizeof(float)) + sizeof(ImU32),
              "ImDrawVert has padding; write its fields one by one");

void WriteCommand(Writer& out, const ImDrawCmd& command) {
  // The renderer skips callbacks without reading their texture.
  out.Value(reinterpret_cast<std::uintptr_t>(command.UserCallback));  // NOLINT(*-reinterpret-cast)
  if (command.UserCallback != nullptr) {
    return;
  }
  out.Value(command.ClipRect.x);
  out.Value(command.ClipRect.y);
  out.Value(command.ClipRect.z);
  out.Value(command.ClipRect.w);
  out.Value(command.GetTexID());
  out.Value(command.VtxOffset);
  out.Value(command.IdxOffset);
  out.Value(command.ElemCount);
}

}  // namespace

void CheckTextureIds(const ImDrawData& draw_data) {
  for (const ImDrawList* list : draw_data.CmdLists) {
    for (const ImDrawCmd& command : list->CmdBuffer) {
      if (command.UserCallback == nullptr) {
        static_cast<void>(command.GetTexID());
      }
    }
  }
}

void CaptureKey::Assign(const ImDrawData& view, Rgba8 background, bool transparent,
                        std::uint64_t texture_generation) {
  bytes_.clear();
  Writer out(bytes_);
  out.Value(texture_generation);
  out.Value(background.r);
  out.Value(background.g);
  out.Value(background.b);
  out.Value(background.a);
  out.Value(transparent);
  out.Value(view.Valid);
  out.Value(view.DisplayPos.x);
  out.Value(view.DisplayPos.y);
  out.Value(view.DisplaySize.x);
  out.Value(view.DisplaySize.y);
  out.Value(view.FramebufferScale.x);
  out.Value(view.FramebufferScale.y);
  out.Value(view.CmdLists.Size);
  for (const ImDrawList* list : view.CmdLists) {
    out.Values(std::span<const ImDrawVert>(list->VtxBuffer.Data,
                                           static_cast<std::size_t>(list->VtxBuffer.Size)));
    out.Values(std::span<const ImDrawIdx>(list->IdxBuffer.Data,
                                          static_cast<std::size_t>(list->IdxBuffer.Size)));
    out.Value(list->CmdBuffer.Size);
    for (const ImDrawCmd& command : list->CmdBuffer) {
      WriteCommand(out, command);
    }
  }
}

std::uint64_t NextCaptureVersion() {
  static std::atomic<std::uint64_t> last{0};
  return ++last;
}

}  // namespace dsb::harness
