#include "save_story_service.h"

#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"
#include "dsb/describe/json_codec.h"
#include "dsb/describe/saved_story_code.h"

#include "lookup.h"
#include "story_args.h"
#include "story_file.h"
#include "story_file_append.h"
#include "story_name.h"

namespace dsb::services {
namespace {

namespace fs = std::filesystem;

/// The story file with its content, when the code may be appended to it.
struct AppendTarget {
  fs::path file{};
  std::string content{};
};

// The args the story is saved with: its own, with the overrides applied, as render does.
Expected<std::unique_ptr<ArgsInstance>> SavedArgs(const StoryEntry& story, const Json& overrides) {
  Expected<std::unique_ptr<ArgsInstance>> args = MakeStoryArgs(story);
  if (!args || overrides.is_null() || (overrides.is_object() && overrides.empty())) {
    return args;
  }
  describe::FieldTree tree = (*args)->Reflect();
  if (Expected<void> applied = describe::ApplyJson(tree, overrides, (*args)->Buffers()); !applied) {
    return Unexpected(std::move(applied).error());
  }
  return args;
}

Expected<std::string> SavedCode(const StoryEntry& story, std::string_view name,
                                ArgsInstance& args) {
  const ComponentEntry& component = *story.component;
  return describe::BuildSavedStoryCode({.component = component.title,
                                        .from = story.name,
                                        .name = name,
                                        .props_type = component.props_type},
                                       args.Reflect(), args.ReflectDefaults());
}

// A failed read or write of the story file, with the file named in the message.
Unexpected<Error> FileError(const Error& error, const fs::path& file) {
  return MakeError(ErrorCode::kIo, std::format("{}: {}", error.message, file.string()),
                   file.string());
}

// The story file and its content, unless appending to it is not allowed or not possible.
Expected<AppendTarget> PrepareAppend(const ComponentEntry& component, const ProjectConfig& config,
                                     std::string_view story_id) {
  Expected<fs::path> file = ResolveStoryFile(component, config);
  if (!file) {
    return Unexpected(std::move(file).error());
  }
  Expected<std::string> content = ReadTextFile(*file);
  if (!content) {
    return FileError(content.error(), *file);
  }
  if (HasSavedStory(*content, story_id)) {
    return MakeError(ErrorCode::kFailedPrecondition,
                     std::format("{} already holds the saved story '{}'; rebuild the storybook "
                                 "to load it",
                                 file->string(), story_id),
                     file->string());
  }
  // Names that differ only in spaces and dashes, such as "Waiting 2" and "Waiting2", give the
  // same variable: a second one would not compile.
  if (const std::string variable = describe::SavedStoryVariable(story_id);
      HasIdentifier(*content, variable)) {
    return MakeError(ErrorCode::kFailedPrecondition,
                     std::format("{} already declares {}, the variable this story would be "
                                 "declared as; choose another name",
                                 file->string(), variable),
                     file->string());
  }
  if (Expected<void> writable = EnsureWritable(*file); !writable) {
    return Unexpected(std::move(writable).error());
  }
  return AppendTarget{.file = std::move(file).value(), .content = std::move(content).value()};
}

// Fills in where the code goes and, when asked, appends it there.
Expected<void> Place(const ComponentEntry& component, const ProjectConfig& config, bool apply,
                     SaveStoryResult& result) {
  Expected<AppendTarget> target = PrepareAppend(component, config, result.story_id);
  if (!target) {
    if (apply) {
      return Unexpected(std::move(target).error());
    }
    result.blocked_reason = std::move(target).error().message;
    return {};
  }
  result.file = target->file;
  result.can_apply = true;
  if (!apply) {
    return {};
  }
  if (Expected<void> written =
          WriteFileAtomic(target->file, AppendBlock(target->content, result.code));
      !written) {
    return FileError(written.error(), target->file);
  }
  result.applied = true;
  return {};
}

}  // namespace

Expected<SaveStoryResult> SaveNewStory(const ProjectContext& project,
                                       const SaveStoryParams& params) {
  const Expected<const StoryEntry*> found = FindStory(*project.registry, params.story);
  if (!found) {
    return Unexpected(found.error());
  }
  const StoryEntry& story = **found;
  const ComponentEntry& component = *story.component;
  Expected<std::string> name = CheckStoryName(params.name);
  if (!name) {
    return Unexpected(std::move(name).error());
  }
  Expected<std::string> id = NewStoryId(component, *name);
  if (!id) {
    return Unexpected(std::move(id).error());
  }
  const Expected<std::unique_ptr<ArgsInstance>> args = SavedArgs(story, params.args);
  if (!args) {
    return Unexpected(args.error());
  }
  Expected<std::string> code = SavedCode(story, *name, **args);
  if (!code) {
    return Unexpected(std::move(code).error());
  }
  SaveStoryResult result{.story_id = std::move(id).value(),
                         .name = std::move(name).value(),
                         .code = std::move(code).value(),
                         .file = component.source_file};
  if (Expected<void> placed = Place(component, *project.config, params.apply, result); !placed) {
    return Unexpected(std::move(placed).error());
  }
  return result;
}

}  // namespace dsb::services
