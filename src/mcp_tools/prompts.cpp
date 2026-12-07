#include "prompts.h"

#include <algorithm>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/slug.h"
#include "dsb/base/strings.h"
#include "dsb/describe/cpp_initializer.h"

#include "prompt_texts.h"

namespace dsb::mcp_tools {
namespace {

mcp::PromptResult UserMessage(std::string description, std::string text) {
  mcp::PromptResult result{.description = std::move(description)};
  result.messages.push_back({.role = mcp::PromptMessage::Role::kUser,
                             .content = mcp::ContentBlock::Text(std::move(text))});
  return result;
}

Error InvalidArgument(std::string message) {
  return Error{.code = ErrorCode::kInvalidArgument, .message = std::move(message)};
}

// The trimmed value of an argument that has to say something.
Expected<std::string> NonEmpty(const mcp::PromptArguments& arguments, std::string_view name) {
  const std::string_view value = Trim(arguments.at(std::string(name)));
  if (value.empty()) {
    return Unexpected(InvalidArgument(std::format("'{}' must not be empty", name)));
  }
  return std::string(value);
}

// A ',' splits filters and a '/' starts a new title level, so neither may appear where the
// title expects one name.
Expected<void> CheckTitlePart(std::string_view value, std::string_view name,
                              std::string_view forbidden) {
  if (value.find_first_of(forbidden) != std::string_view::npos) {
    return Unexpected(InvalidArgument(std::format(
        "'{}' may not contain {}: the title is Category/Name and filters split at commas", name,
        forbidden == "," ? "','" : "'/' or ','")));
  }
  return {};
}

// The name becomes the C++ type name, made of its ASCII letters and digits only: one written
// otherwise, or starting with a digit, would make none, or a mangled one.
Expected<void> CheckTypeName(std::string_view name) {
  const std::string type = describe::PascalCaseName(name);
  const bool ascii =
      std::ranges::all_of(name, [](char c) { return static_cast<unsigned char>(c) < 0x80U; });
  if (!ascii || type.empty() || (type.front() >= '0' && type.front() <= '9')) {
    return Unexpected(InvalidArgument(
        "'name' becomes the C++ type name (StatusBadge for Status badge): write it in ASCII, "
        "starting with a letter"));
  }
  return {};
}

// Every level of the category names one: "Display/" would make the title "Display//Name".
Expected<void> CheckCategoryLevels(std::string_view category) {
  for (const std::string_view level : Split(category, '/')) {
    if (Trim(level).empty()) {
      return Unexpected(InvalidArgument(std::format(
          "'category' has an empty level in '{}': name each, as in Inputs/Numeric", category)));
    }
  }
  return {};
}

Expected<NewComponentFacts> NewComponentFactsOf(const mcp::PromptArguments& arguments,
                                                const services::WorkbenchService& service,
                                                const WorkbenchToolOptions& options) {
  Expected<std::string> name = NonEmpty(arguments, "name");
  Expected<std::string> category = name ? NonEmpty(arguments, "category") : name;
  Expected<std::string> description = category ? NonEmpty(arguments, "description") : category;
  if (!description) {
    return Unexpected(std::move(description).error());
  }
  if (Expected<void> checked = CheckTitlePart(*name, "name", "/,"); !checked) {
    return Unexpected(checked.error());
  }
  if (Expected<void> checked = CheckTitlePart(*category, "category", ","); !checked) {
    return Unexpected(checked.error());
  }
  if (Expected<void> checked = CheckTypeName(*name); !checked) {
    return Unexpected(checked.error());
  }
  if (Expected<void> checked = CheckCategoryLevels(*category); !checked) {
    return Unexpected(checked.error());
  }
  NewComponentFacts facts{.title = std::format("{}/{}", *category, *name),
                          .category = std::move(category).value(),
                          .name = std::move(name).value(),
                          .description = std::move(description).value(),
                          .write_allowed = options.allow_write,
                          .program = options.program,
                          .modes = service.Modes()};
  // The id is a slug of the title, so "Display/Status Badge" would take the id of
  // "Display/Status badge", which the registry refuses at the next start.
  const ComponentEntry* existing = service.Stories().FindComponent(facts.title);
  if (existing == nullptr) {
    existing = service.Stories().FindComponent(MakeComponentId(facts.title));
  }
  if (existing != nullptr) {
    return Unexpected(
        InvalidArgument(std::format("{} already exists as {}; review it with review_component",
                                    existing->title, existing->id)));
  }
  for (const services::ComponentSummary& component : service.ListComponents({}).components) {
    if (component.category == facts.category) {
      facts.neighbours.push_back(component.id);
    }
    if (std::ranges::find(facts.categories, component.category) == facts.categories.end()) {
      facts.categories.push_back(component.category);
    }
  }
  return facts;
}

Expected<ReviewFacts> ReviewFactsOf(const mcp::PromptArguments& arguments,
                                    const services::WorkbenchService& service) {
  const std::string wanted(Trim(arguments.at("component")));
  Expected<std::string> docs = service.ComponentDocs(wanted);
  if (!docs) {
    return Unexpected(std::move(docs).error());
  }
  const ComponentEntry* component = service.Stories().FindComponent(wanted);
  ReviewFacts facts{.id = component->id,
                    .title = component->title,
                    .docs = std::move(docs).value(),
                    .modes = service.Modes()};
  facts.stories.reserve(component->stories.size());
  for (const StoryEntry& story : component->stories) {
    facts.stories.push_back(story.id);
  }
  return facts;
}

Expected<VisualChangeFacts> VisualChangeFactsOf(const mcp::PromptArguments& arguments,
                                                const services::WorkbenchService& service,
                                                const WorkbenchToolOptions& options) {
  const auto filter = arguments.find("filter");
  VisualChangeFacts facts{
      .filter = filter == arguments.end() ? std::string() : std::string(Trim(filter->second)),
      .write_allowed = options.allow_write,
      .program = options.program};
  if (service.ListStories({.pattern = facts.filter}).stories.empty()) {
    // As run_tests says it: without a filter, nothing matches only when there is nothing.
    return Unexpected(Error{.code = ErrorCode::kNotFound,
                            .message = facts.filter.empty()
                                           ? std::string("The storybook has no stories; check "
                                                         "that its story files are built into it")
                                           : std::format("No story matches '{}'", facts.filter)});
  }
  return facts;
}

mcp::Prompt NewComponentPrompt(const services::WorkbenchService& service,
                               const WorkbenchToolOptions& options) {
  return {.name = "new_component",
          .title = "Create a component",
          .description =
              "Write a new component with its props, Describe and stories the way "
              "the conventions ask, then look at it and test it",
          .arguments = {{.name = "name",
                         .description = "The component's name, e.g. Status badge",
                         .required = true},
                        {.name = "category",
                         .description = "Its category, e.g. Display",
                         .required = true},
                        {.name = "description",
                         .description = "What it is for and how it should behave",
                         .required = true}},
          .handler = [&service, options](
                         const mcp::PromptArguments& arguments) -> Expected<mcp::PromptResult> {
            const Expected<NewComponentFacts> facts =
                NewComponentFactsOf(arguments, service, options);
            if (!facts) {
              return Unexpected(facts.error());
            }
            return UserMessage(std::format("Create {}", facts->title), NewComponentText(*facts));
          }};
}

mcp::Prompt ReviewComponentPrompt(const services::WorkbenchService& service) {
  return {
      .name = "review_component",
      .title = "Review a component",
      .description =
          "Review a component against the conventions in every theme and at "
          "several scales, and report the problems without changing files",
      .arguments = {{.name = "component",
                     .description = "Component id or title from list_components",
                     .required = true}},
      .handler = [&service](const mcp::PromptArguments& arguments) -> Expected<mcp::PromptResult> {
        const Expected<ReviewFacts> facts = ReviewFactsOf(arguments, service);
        if (!facts) {
          return Unexpected(facts.error());
        }
        return UserMessage(std::format("Review {}", facts->title), ReviewComponentText(*facts));
      }};
}

mcp::Prompt VisualChangePrompt(const services::WorkbenchService& service,
                               const WorkbenchToolOptions& options) {
  return {.name = "describe_visual_change",
          .title = "Describe a visual change",
          .description =
              "Compare the stories with their baselines and write a change "
              "description that says what changed and whether it looks intended",
          .arguments = {{.name = "filter",
                         .description = "Comma-separated globs on story ids and paths; "
                                        "default: every story"}},
          .handler = [&service, options](
                         const mcp::PromptArguments& arguments) -> Expected<mcp::PromptResult> {
            const Expected<VisualChangeFacts> facts =
                VisualChangeFactsOf(arguments, service, options);
            if (!facts) {
              return Unexpected(facts.error());
            }
            return UserMessage("Describe the visual changes", VisualChangeText(*facts));
          }};
}

}  // namespace

std::vector<mcp::Prompt> WorkbenchPrompts(const services::WorkbenchService& service,
                                          const WorkbenchToolOptions& options) {
  std::vector<mcp::Prompt> prompts;
  prompts.push_back(NewComponentPrompt(service, options));
  prompts.push_back(ReviewComponentPrompt(service));
  prompts.push_back(VisualChangePrompt(service, options));
  return prompts;
}

}  // namespace dsb::mcp_tools
