// Schemas of the drawing tools.

#include "render_arguments.h"
#include "schema_builder.h"
#include "schemas.h"

namespace dsb::mcp_tools::schemas {
namespace {

using schema::kOptional;

Json States() {
  return schema::ArrayOf(schema::Enum(kForcedStates),
                         "Interaction states to force onto the story's primary control");
}

Json Background() {
  return schema::String("A background zone of the host, e.g. surface or sunken");
}

Json MaxImageSize() {
  return schema::IntegerBetween(kMinImageSide, kMaxImageSide,
                                "The image is scaled down to fit this many pixels; default: the "
                                "project's mcp.imageMaxSide");
}

Json AxisList(std::string_view axis) {
  return schema::ArrayOf(schema::String(), axis);
}

}  // namespace

Json RenderInput() {
  return schema::Object(
      {{"story", StoryId()},
       {"args", Args(), kOptional},
       {"mode", schema::String("e.g. \"light,compact,150\"; any axis left out keeps its default"),
        kOptional},
       {"viewport", schema::String("e.g. phone, 800x600 or auto; replaces the mode's viewport"),
        kOptional},
       {"state", States(), kOptional},
       {"background", Background(), kOptional},
       {"maxImageSize", MaxImageSize(), kOptional}});
}

Json RenderOutput() {
  return schema::Object(
      {{"story", schema::String()},
       {"mode", schema::String("The canonical mode the story was drawn in")},
       {"image", ImageSize("The attached image, possibly scaled down")},
       {"metrics", Metrics()},
       {"logs", schema::ArrayOf(LogEntry(), "What the story and ImGui logged while drawing")},
       {"actions", schema::ArrayOf(ActionRecord(), "What the story reported through Ctx")},
       {"args", schema::AnyObject("The args the story was drawn with, every field")}});
}

Json MatrixInput() {
  return schema::Object(
      {{"story", StoryId()},
       {"modes",
        schema::ArrayOf(schema::String(),
                        "Mode matrix expressions: tokens of one axis are alternatives, axes "
                        "combine (\"dark,light\" with scales [\"100\",\"150\"] is 4 modes); "
                        "default: the story's test modes, or the default mode when an axis "
                        "list is given"),
        kOptional},
       {"themes", AxisList("Themes to add to every expression"), kOptional},
       {"accents", AxisList("Accents to add to every expression"), kOptional},
       {"densities", AxisList("Densities to add to every expression"), kOptional},
       {"locales", AxisList("Locales to add to every expression"), kOptional},
       {"scales", AxisList("Scales in percent to add to every expression"), kOptional},
       {"viewports", AxisList("Viewports to add to every expression"), kOptional},
       {"args", Args(), kOptional},
       {"state", States(), kOptional},
       {"background", Background(), kOptional},
       {"columns",
        schema::IntegerBetween(0, kMaxMatrixColumns,
                               "Columns of the contact sheet; 0: as square as possible"),
        kOptional},
       {"maxImageSize", MaxImageSize(), kOptional}});
}

Json MatrixOutput() {
  const Json cell =
      schema::Object({{"mode", schema::String()},
                      {"metrics", Metrics(), kOptional},
                      {"error", Error(), kOptional}},
                     "One mode: its metrics, or why the story could not be drawn in it");
  return schema::Object({{"story", schema::String()},
                         {"cells", schema::ArrayOf(cell, "In the order of the sheet")},
                         {"sheet", ImageSize("The attached contact sheet")}});
}

Json OpenInGuiInput() {
  return schema::Object(
      {{"story", StoryId("The story to show first; the window lists the others too")},
       {"args", Args(), kOptional},
       {"mode", schema::String("e.g. \"light,compact,150\"; any axis left out keeps its default"),
        kOptional}});
}

Json OpenInGuiOutput() {
  return schema::Object(
      {{"pid", schema::IntegerFrom(1, "The window's process id")},
       {"story", schema::String()},
       {"mode", schema::String("The canonical mode it opens in")},
       {"args", schema::AnyObject("The args it opens with; empty: the story's")}});
}

}  // namespace dsb::mcp_tools::schemas
