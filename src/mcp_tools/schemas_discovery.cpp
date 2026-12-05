// Schemas of the discovery tools.

#include "schema_builder.h"
#include "schemas.h"

namespace dsb::mcp_tools::schemas {

using schema::kOptional;

Json ListFilterInput() {
  return schema::Object(
      {{"filter",
        schema::String("Comma-separated globs on ids and title paths, e.g. \"Display/*\" or "
                       "\"*--default\"; leave out to list everything"),
        kOptional}});
}

Json ListComponentsOutput() {
  return schema::Object({{"components", schema::ArrayOf(ComponentSummary(), "Sorted by id")}});
}

Json ListStoriesOutput() {
  return schema::Object(
      {{"stories", schema::ArrayOf(StorySummary(), "By component, then in declaration order")}});
}

Json StoryInput() {
  return schema::Object({{"story", schema::String("Story id from list_stories")}});
}

Json StoryInfoOutput() {
  return schema::Object(
      {{"story", StorySummary()},
       {"path", schema::String("Category, component and story name")},
       {"doc", schema::String("The story's Markdown")},
       {"component", ComponentSummary()},
       {"schema", schema::AnyObject("JSON Schema of the args; its defaults are this story's "
                                    "initial values, which args override partially")},
       {"args", schema::AnyObject("The story's initial args, every field")},
       {"overrides", schema::AnyValue("The fields the story changes from the props' defaults")},
       {"snippet", schema::String("The C++ call that draws the component with these args")},
       {"siblings", schema::ArrayOf(StorySummary(), "The component's other stories")},
       {"modes", schema::ArrayOf(schema::String(), "Test modes")},
       {"budget", Budget()},
       {"snapshot", SnapshotOptions()},
       {"hasCustomRender", schema::Boolean("The story replaces the component's render")}});
}

}  // namespace dsb::mcp_tools::schemas
