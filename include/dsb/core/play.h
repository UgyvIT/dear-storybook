#pragma once

#include <string_view>

namespace dsb {

/// The interaction script of a story ("click the badge, expect one 'clicked' action"). Items
/// are addressed by their ImGui id or label path. Stories can declare play functions now; the
/// play runner that executes them arrives with interaction testing, and until then they are
/// listed but not run.
class Play {
 public:
  Play() = default;
  Play(const Play&) = delete;
  Play& operator=(const Play&) = delete;
  Play(Play&&) = delete;
  Play& operator=(Play&&) = delete;
  virtual ~Play() = default;

  virtual void Click(std::string_view item) = 0;
  virtual void Hover(std::string_view item) = 0;
  virtual void Type(std::string_view item, std::string_view text) = 0;
  /// Lets `frames` frames pass, e.g. for an animation.
  virtual void Wait(int frames) = 0;
  /// Fails the play test unless the action was reported exactly `count` times so far.
  virtual void ExpectAction(std::string_view name, int count) = 0;
};

}  // namespace dsb
