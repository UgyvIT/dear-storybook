#include "structural_edit.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/describe/json_codec.h"

namespace dsb::controls {
namespace {

Json::json_pointer Pointer(std::string_view path) {
  return Json::json_pointer(std::string(path));
}

}  // namespace

Json WithValueAt(const describe::FieldTree& tree, std::string_view path, Json value) {
  Json args = describe::ToJson(tree);
  args[Pointer(path)] = std::move(value);
  return args;
}

Json WithElementAdded(const describe::FieldTree& tree, const describe::Field& list) {
  Json args = describe::ToJson(tree);
  args[Pointer(list.path)].push_back(describe::FieldToJson(describe::ElementPrototypeOf(list)));
  return args;
}

Json WithElementRemoved(const describe::FieldTree& tree, const describe::Field& list,
                        std::size_t index) {
  Json args = describe::ToJson(tree);
  Json& elements = args[Pointer(list.path)];
  if (elements.is_array() && index < elements.size()) {
    elements.erase(index);
  }
  return args;
}

Json WithElementMoved(const describe::FieldTree& tree, const describe::Field& list,
                      std::size_t from, std::size_t to) {
  Json args = describe::ToJson(tree);
  Json& elements = args[Pointer(list.path)];
  if (!elements.is_array() || from >= elements.size() || to >= elements.size() || from == to) {
    return args;
  }
  Json element = std::move(elements[from]);
  elements.erase(from);
  elements.insert(elements.begin() + static_cast<Json::difference_type>(to), std::move(element));
  return args;
}

Json WithOptionalEngaged(const describe::FieldTree& tree, const describe::Field& optional,
                         bool engaged) {
  Json value = engaged ? describe::FieldToJson(describe::ElementPrototypeOf(optional)) : Json();
  return WithValueAt(tree, optional.path, std::move(value));
}

}  // namespace dsb::controls
