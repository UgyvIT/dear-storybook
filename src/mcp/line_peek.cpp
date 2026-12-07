#include "dsb/mcp/line_peek.h"

#include <string>
#include <string_view>

#include "dsb/mcp/json_rpc.h"

namespace dsb::mcp {
namespace {

using Event = nlohmann::json::parse_event_t;

// Keeps the members PeekLine reads: id, method, params and whether there is a result or an
// error at the top, and the tool's name in params. Everything below them, such as a result's
// image, is dropped as soon as it is parsed.
bool Keep(int depth, Event event, const Json& parsed, bool& in_params) {
  if (event != Event::key) {
    return true;
  }
  const auto& key = parsed.get_ref<const std::string&>();
  if (depth == 1) {
    in_params = key == "params";
    return key == "id" || key == "method" || key == "params" || key == "result" || key == "error";
  }
  return depth == 2 && in_params && key == "name";
}

}  // namespace

LinePeek PeekLine(std::string_view line) {
  if (JsonNestingDepth(line) > kMaxJsonDepth) {
    return {};  // copying such an id would overflow the stack; the server refuses the line
  }
  bool in_params = false;
  const Json message = Json::parse(
      line,
      [&in_params](int depth, Event event, Json& parsed) {
        return Keep(depth, event, parsed, in_params);
      },
      /*allow_exceptions=*/false);
  if (!message.is_object()) {
    return {};
  }
  LinePeek peek;
  const auto id = message.find("id");
  const auto method = message.find("method");
  const bool has_id = id != message.end() && !id->is_null();
  if (has_id && !RequestId::FromJson(*id)) {
    return {};  // true, {} or [1]: no request the worker answers by its id
  }
  if (method != message.end() && method->is_string()) {
    peek.method = method->get<std::string>();
    peek.kind = has_id ? LinePeek::Kind::kRequest : LinePeek::Kind::kNotification;
  } else if (method == message.end() && has_id
             && (message.contains("result") || message.contains("error"))) {
    peek.kind = LinePeek::Kind::kResponse;
  } else {
    return {};
  }
  if (has_id) {
    peek.id = *id;
  }
  const auto params = message.find("params");
  if (peek.method == "tools/call" && params != message.end() && params->is_object()) {
    if (const auto name = params->find("name"); name != params->end() && name->is_string()) {
      peek.tool = name->get<std::string>();
    }
  }
  return peek;
}

}  // namespace dsb::mcp
