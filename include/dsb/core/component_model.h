#pragma once

// The type-erased args of a story, built from the shared copies of a component's stories.

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "dsb/core/args_instance.h"
#include "dsb/core/decorators.h"
#include "dsb/core/registry.h"
#include "dsb/core/story.h"
#include "dsb/describe/reflector.h"

namespace dsb::detail {

/// What the stories of one component share: copies of its render function, decorators and
/// stories. Immutable once shared; ExtraStories extends a copy.
template <class Props>
struct ComponentModel {
  std::function<void(Props&, Ctx&)> render{};
  Decorators decorators{};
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

/// The registry entry of story `index` of `model`: copies what the tools read and creates args
/// from the shared model, so the Story objects are not referenced afterwards. The story's
/// decorators apply over the component's.
template <class Props>
[[nodiscard]] StoryEntry MakeStoryEntry(const std::shared_ptr<const ComponentModel<Props>>& model,
                                        std::size_t index) {
  const Story<Props>& story = model->stories[index];
  StoryEntry entry;
  entry.name = std::string(story.name);
  entry.doc = std::string(story.doc);
  entry.modes.assign(story.modes.begin(), story.modes.end());
  entry.budget = story.budget;
  entry.decorators = MergeDecorators(model->decorators, story.decorators);
  entry.snapshot = story.snapshot;
  entry.forced = story.forced;
  entry.has_custom_render = static_cast<bool>(story.render);
  entry.play = story.play;
  entry.make_args = [model, index] {
    return std::unique_ptr<ArgsInstance>(std::make_unique<StoryArgs<Props>>(model, index));
  };
  return entry;
}

}  // namespace dsb::detail
