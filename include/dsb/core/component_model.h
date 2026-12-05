#pragma once

// The type-erased args of a story, built from the shared copies of a component's stories.

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "dsb/core/args_instance.h"
#include "dsb/core/story.h"
#include "dsb/describe/reflector.h"

namespace dsb::detail {

/// What the stories of one component share: copies of its render function and stories.
template <class Props>
struct ComponentModel {
  std::function<void(Props&, Ctx&)> render{};
  std::vector<Story<Props>> stories{};
};

/// The ArgsInstance of one story of one component.
template <class Props>
class StoryArgs final : public ArgsInstance {
 public:
  StoryArgs(std::shared_ptr<const ComponentModel<Props>> model, std::size_t story_index)
      : model_(std::move(model)), story_index_(story_index) {
    Reset();
  }

  void Reset() override {
    initial_ = Props{};
    if (const auto& args = Model().args) {
      args(initial_);
    }
    live_ = initial_;
    Buffers().Clear();  // after live_ no longer views into the buffers
  }

  [[nodiscard]] describe::FieldTree Reflect() override {
    return describe::Reflect(live_, Buffers());
  }
  [[nodiscard]] describe::FieldTree ReflectDefaults() override {
    return describe::Reflect(defaults_);
  }
  [[nodiscard]] describe::FieldTree ReflectInitial() override {
    return describe::Reflect(initial_);
  }

  void Render(Ctx& ctx) override {
    if (const auto& render = Model().render) {
      render(live_, ctx);
    } else if (model_->render) {
      model_->render(live_, ctx);
    }
  }

 private:
  [[nodiscard]] const Story<Props>& Model() const { return model_->stories[story_index_]; }

  std::shared_ptr<const ComponentModel<Props>> model_;
  std::size_t story_index_;
  Props defaults_{};
  Props initial_{};
  Props live_{};
};

}  // namespace dsb::detail
