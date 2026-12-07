#include "resources.h"

#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/json.h"
#include "dsb/base/strings.h"

#include "story_images.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::string_view kConventionsUri = "dsb://conventions";
constexpr std::string_view kComponentTemplate = "dsb://components/{id}";
constexpr std::string_view kSchemaTemplate = "dsb://schema/{id}";

constexpr std::string_view kMarkdown = "text/markdown";
constexpr std::string_view kJsonSchema = "application/schema+json";

// The value of the template's {id}, if `uri` matches it.
std::optional<std::string> IdIn(std::string_view uri_template, std::string_view uri) {
  std::optional<mcp::UriVariables> variables = mcp::MatchUriTemplate(uri_template, uri);
  if (!variables) {
    return std::nullopt;
  }
  return std::move(variables->at("id"));
}

std::vector<mcp::ResourceContents> One(mcp::ResourceContents contents) {
  std::vector<mcp::ResourceContents> all;
  all.push_back(std::move(contents));
  return all;
}

class Resources final : public mcp::ResourceProvider {
 public:
  explicit Resources(const services::WorkbenchService& service) : service_(&service) {}

  [[nodiscard]] std::vector<mcp::Resource> List() const override {
    const services::ListComponentsResult components = service_->ListComponents({});
    std::vector<mcp::Resource> resources;
    resources.reserve(1 + (2 * components.components.size()));
    resources.push_back({.uri = std::string(kConventionsUri),
                         .name = "conventions",
                         .title = "Component conventions",
                         .description = "The contract every component follows and the "
                                        "project's own rules; read it before writing one",
                         .mime_type = std::string(kMarkdown)});
    for (const services::ComponentSummary& component : components.components) {
      resources.push_back({.uri = std::format("dsb://components/{}", component.id),
                           .name = std::format("components/{}", component.id),
                           .title = std::format("{} docs", component.title),
                           .description = DocSummary(component.doc),
                           .mime_type = std::string(kMarkdown)});
      resources.push_back({.uri = std::format("dsb://schema/{}", component.id),
                           .name = std::format("schema/{}", component.id),
                           .title = std::format("{} args schema", component.title),
                           .description = std::format("JSON Schema of {}'s args", component.title),
                           .mime_type = std::string(kJsonSchema)});
    }
    for (mcp::Resource& image : StoryImageResources(*service_)) {
      resources.push_back(std::move(image));
    }
    return resources;
  }

  [[nodiscard]] std::vector<mcp::ResourceTemplate> Templates() const override {
    return {{.uri_template = std::string(kComponentTemplate),
             .name = "component-docs",
             .title = "Component docs",
             .description = "A component's description, props table, usage snippet and stories; "
                            "id from list_components",
             .mime_type = std::string(kMarkdown)},
            {.uri_template = std::string(kSchemaTemplate),
             .name = "args-schema",
             .title = "Args schema",
             .description = "The JSON Schema of a component's args, or of a story's with the "
                            "story's args as defaults; id from list_components or list_stories",
             .mime_type = std::string(kJsonSchema)},
            StoryImageTemplate()};
  }

  [[nodiscard]] Expected<std::vector<mcp::ResourceContents>> Read(
      std::string_view uri) const override {
    if (uri == kConventionsUri) {
      return One(mcp::ResourceContents::Text(std::string(uri), std::string(kMarkdown),
                                             service_->Conventions()));
    }
    if (const std::optional<std::string> id = IdIn(kComponentTemplate, uri)) {
      Expected<std::string> docs = service_->ComponentDocs(*id);
      if (!docs) {
        return Unexpected(std::move(docs).error());
      }
      return One(mcp::ResourceContents::Text(std::string(uri), std::string(kMarkdown),
                                             std::move(docs).value()));
    }
    if (const std::optional<std::string> id = IdIn(kSchemaTemplate, uri)) {
      const Expected<Json> schema = service_->Schema(*id);
      if (!schema) {
        return Unexpected(schema.error());
      }
      return One(mcp::ResourceContents::Text(std::string(uri), std::string(kJsonSchema),
                                             DumpJsonPretty(*schema)));
    }
    if (const std::optional<std::string> id = IdIn(kStoryImageTemplate, uri)) {
      Expected<mcp::ResourceContents> image = DrawStoryImage(*service_, uri, *id);
      if (!image) {
        return Unexpected(std::move(image).error());
      }
      return One(std::move(image).value());
    }
    return Unexpected(Error{.code = ErrorCode::kNotFound,
                            .message = std::format("There is no resource at '{}'; the storybook "
                                                   "serves {}, {}, {} and {}",
                                                   uri, kConventionsUri, kComponentTemplate,
                                                   kSchemaTemplate, kStoryImageTemplate)});
  }

 private:
  const services::WorkbenchService* service_;
};

}  // namespace

std::string DocSummary(std::string_view markdown) {
  std::vector<std::string_view> paragraph;
  for (const std::string_view raw : Split(markdown, '\n')) {
    const std::string_view line = Trim(raw);
    if (line.empty() || line.starts_with('#')) {
      if (!paragraph.empty()) {
        break;
      }
      continue;  // a blank line or a heading before the first paragraph
    }
    paragraph.push_back(line);
  }
  return Join(paragraph, " ");
}

std::unique_ptr<mcp::ResourceProvider> WorkbenchResources(
    const services::WorkbenchService& service) {
  return std::make_unique<Resources>(service);
}

}  // namespace dsb::mcp_tools
