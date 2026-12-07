#pragma once

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/ctx.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/field.h"
#include "dsb/describe/json_codec.h"

namespace dsb {

/// One live, type-erased props object of a story, plus the two reference instances the tools
/// compare it with. Created per session from StoryEntry::make_args.
class ArgsInstance {
 public:
  ArgsInstance() = default;
  ArgsInstance(const ArgsInstance&) = delete;
  ArgsInstance& operator=(const ArgsInstance&) = delete;
  ArgsInstance(ArgsInstance&&) = delete;
  ArgsInstance& operator=(ArgsInstance&&) = delete;
  virtual ~ArgsInstance() = default;

  /// Restores the story's initial args (Props{} with the story's args function applied) and
  /// drops every buffer. Trees reflected earlier are invalid afterwards.
  virtual void Reset() = 0;
  /// The live props: controls, JSON overrides and the render function all use this instance.
  [[nodiscard]] virtual describe::FieldTree Reflect() = 0;
  /// A value-initialized Props{}: the reference of code snippets, schemas and docs.
  [[nodiscard]] virtual describe::FieldTree ReflectDefaults() = 0;
  /// The story's initial args: what "reset" returns to and "modified" is measured against.
  [[nodiscard]] virtual describe::FieldTree ReflectInitial() = 0;
  /// Draws the story with the live props: the story's render, or else the component's.
  virtual void Render(Ctx& ctx) = 0;

  /// Overrides some of the live props from JSON, as describe::ApplyJson does. A call that fails
  /// changes nothing: the members it had applied are undone.
  [[nodiscard]] Expected<void> ApplyJson(const Json& partial, describe::ReadOnly read_only);

  /// Storage for view-typed members of the live props.
  [[nodiscard]] describe::ArgBuffers& Buffers() noexcept { return buffers_; }

 private:
  describe::ArgBuffers buffers_;
};

}  // namespace dsb
