#pragma once

#include <cstdint>
#include <string>

namespace dsb::app_platform {

/// A finger on a touch screen, as the shell received it from the platform.
struct TouchEvent {
  /// kCancel: the system took the touch away (a gesture of its own, an incoming call); whatever
  /// the finger started must not complete.
  enum class Phase : std::uint8_t { kDown, kMove, kUp, kCancel };
  Phase phase = Phase::kDown;
  std::int64_t finger = 0;  ///< The same from the finger's kDown to its kUp or kCancel.
  float x = 0.0F;           ///< In window coordinates, those of Dear ImGui's mouse.
  float y = 0.0F;
  double time = 0.0;  ///< Seconds, monotonic.
};

/// What the platform shell runs. The shell owns the window, the OpenGL context, the Dear ImGui
/// context with its SDL3 and OpenGL 3 backends, and the main loop; the client owns everything it
/// draws (fonts, theme, panels, textures). Every call happens on the main thread with the shell's
/// ImGui context and OpenGL context current, so the client may call ImGui directly and register
/// textures with ImGui::RegisterUserTexture (the renderer backend supports dynamic textures).
class PlatformClient {
 public:
  virtual ~PlatformClient() = default;

  /// Called once, after the ImGui context and backends exist and before the first frame: load
  /// fonts and apply the theme here. `content_scale` is the display's UI scale from
  /// SDL_GetDisplayContentScale (1 at 100 %, 2 at 200 %); apply it as ImGuiStyle::FontScaleDpi
  /// and ImGuiStyle::ScaleAllSizes. The window size was already scaled by it.
  virtual void Setup(float content_scale) = 0;

  /// Draws one frame; called between ImGui::NewFrame() and ImGui::Render().
  virtual void Frame() = 0;

  /// True while something animates or has input focus: the shell then renders at the display
  /// rate. Otherwise it waits for input (idle throttling), renders a few frames after each event
  /// so that ImGui settles, and wakes up a few times a second so that delayed UI (tooltips)
  /// still appears.
  [[nodiscard]] virtual bool WantsContinuousFrames() const = 0;

  /// True to end the main loop after the current frame, as if the window had been closed.
  [[nodiscard]] virtual bool WantsToQuit() const { return false; }

  /// Saves what has to survive the window (settings, layout) and goes on running. Called between
  /// frames where the window can disappear without Shutdown: in the browser, whenever the page
  /// is hidden, which is the last sure moment before it is closed.
  virtual void Save() {}

  /// What the client shows, as one JSON object, for automated checks of a page: in the browser
  /// the shell adds the frames drawn and the content scale, and the page hands the result to
  /// scripts as Module.dsbState(). Called between frames, with the contexts current.
  [[nodiscard]] virtual std::string StateJson() const { return "{}"; }

  /// A finger touched the window, moved on it or left it; true to take the touch. The shell
  /// makes no mouse of fingers by itself: the touches a client does not take, it turns into the
  /// mouse input a mouse-only client expects (the first finger down moves the mouse and holds
  /// its left button, the others are ignored until it lifts, and nothing stays hovered after).
  [[nodiscard]] virtual bool Touch(const TouchEvent& /*event*/) { return false; }

  /// True while a text field waits for typing and the touch in progress, if any, taps rather
  /// than scrolls: in the browser, the page then opens the phone's on-screen keyboard, which it
  /// may do only while it handles the tap. Between frames.
  [[nodiscard]] virtual bool WantsKeyboard() const { return false; }

  /// Called once after the last frame, while the ImGui and OpenGL contexts still exist: the last
  /// moment to release what lives in them. Textures that are still registered with ImGui are
  /// destroyed by the renderer backend right afterwards. No ImGui call is allowed after it.
  virtual void Shutdown() {}
};

}  // namespace dsb::app_platform
