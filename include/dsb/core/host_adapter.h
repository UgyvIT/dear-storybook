#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/type_name.h"
#include "dsb/core/mode.h"

namespace dsb {

/// The host project's knowledge of its own look: how to switch theme, accent, density, scale
/// and locale, and which fonts to load. DearStorybook calls it on the current ImGui context of
/// each story session. Register one per storybook with DSB_REGISTER_HOST_ADAPTER (or a static
/// HostAdapterRegistrar<T>); without one the built-in default adapter is used.
class HostAdapter {
 public:
  HostAdapter() = default;
  HostAdapter(const HostAdapter&) = delete;
  HostAdapter& operator=(const HostAdapter&) = delete;
  HostAdapter(HostAdapter&&) = delete;
  HostAdapter& operator=(HostAdapter&&) = delete;
  virtual ~HostAdapter() = default;

  /// Applies theme, accent, density, scale and locale to the current ImGui context. Called
  /// when a session's context is made, and again before a frame whenever another session's
  /// context ran in between, so state the adapter keeps in globals always belongs to the
  /// context being drawn.
  virtual void ApplyMode(const Mode& mode) = 0;
  /// Adds the host's fonts to the current context's atlas. Called once per context.
  virtual void LoadFonts(float scale) = 0;
  /// Called at the start of every story frame, before the story renders.
  virtual void BeginFrame(float /*dt*/) {}
  /// Releases per-frame host state once after each successful BeginFrame, even on failure.
  /// Runs before rasterization and capture. Release only host state, without calling ImGui.
  /// A throwing BeginFrame must undo its own changes.
  virtual void EndFrame() noexcept {}
  /// The values the host supports on each axis.
  [[nodiscard]] virtual ModeSpace Modes() const { return {}; }
  /// The packed RGBA (0xAABBGGRR, ImGui's IM_COL32 layout) of a background zone named in
  /// ModeSpace::backgrounds, or nullopt to use DearStorybook's default for the zone.
  [[nodiscard]] virtual std::optional<std::uint32_t> BackgroundColor(
      std::string_view /*zone*/) const {
    return std::nullopt;
  }
};

/// Holds the factory of the registered host adapter. The first registration wins; later ones
/// are remembered as conflicts so tools can report them (static initialization order across
/// translation units is unspecified, so "last wins" would be arbitrary).
class HostAdapterSlot {
 public:
  using Factory = std::function<std::unique_ptr<HostAdapter>()>;

  static HostAdapterSlot& Global();

  void Register(std::string name, Factory factory);
  /// A new adapter from the registered factory, or null when none is registered.
  [[nodiscard]] std::unique_ptr<HostAdapter> Create() const;
  /// The registered adapter's type name, or empty.
  [[nodiscard]] std::string Name() const;
  /// Type names of adapters whose registration was ignored.
  [[nodiscard]] std::vector<std::string> Conflicts() const;

 private:
  mutable std::mutex mutex_;
  std::string name_;
  Factory factory_;
  std::vector<std::string> conflicts_;
};

/// Registers Adapter (default-constructible) in the global slot when constructed.
template <class Adapter>
struct HostAdapterRegistrar {
  HostAdapterRegistrar() {
    HostAdapterSlot::Global().Register(std::string(TypeName<Adapter>()), [] {
      return std::unique_ptr<HostAdapter>(std::make_unique<Adapter>());
    });
  }
};

/// A new instance of the registered host adapter, or null.
[[nodiscard]] inline std::unique_ptr<HostAdapter> CreateHostAdapter() {
  return HostAdapterSlot::Global().Create();
}

}  // namespace dsb

/// Place once in the adapter's .cpp: DSB_REGISTER_HOST_ADAPTER(orbis::StorybookAdapter);
/// A macro because it must define a namespace-scope object in the including file.
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define DSB_REGISTER_HOST_ADAPTER(Adapter)                                                   \
  namespace {                                                                                \
  [[maybe_unused]] const ::dsb::HostAdapterRegistrar<Adapter> dsb_host_adapter_registrar_{}; \
  }
