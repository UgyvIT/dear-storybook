#pragma once

#include <cstddef>
#include <span>

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/detail/container_traits.h"
#include "dsb/describe/detail/scalar_ops.h"
#include "dsb/describe/field.h"

namespace dsb::describe::detail {

/// FieldOps::is_engaged / set_engaged for std::optional<T>. Engaging value-initializes.
template <class T>
[[nodiscard]] bool IsEngaged(const Field& field) {
  return Member<T>(field).has_value();
}

template <class T>
void SetEngaged(const Field& field, bool engaged) {
  T& optional = Member<T>(field);
  if (!engaged) {
    optional.reset();
  } else if (!optional.has_value()) {
    optional.emplace();
  }
}

/// Points a span member at a vector owned by `buffers`, copying its current elements unless it
/// already points there. Returns the owned vector.
template <class T>
auto& MaterializeSpan(T& span, ArgBuffers& buffers) {
  using Element = typename ListTraits<T>::Element;
  auto& owned = buffers.VectorFor<Element>(&span);
  if (owned.data() != span.data() || owned.size() != span.size()) {
    owned.assign(span.begin(), span.end());
    span = T(owned);
  }
  return owned;
}

/// FieldOps::size / resize for lists.
template <class T>
[[nodiscard]] std::size_t ListSize(const Field& field) {
  return Member<T>(field).size();
}

template <class T>
void ResizeList(const Field& field, std::size_t size, ArgBuffers& buffers) {
  T& list = Member<T>(field);
  if constexpr (ListTraits<T>::kIsSpan) {
    auto& owned = MaterializeSpan(list, buffers);
    owned.resize(size);
    list = T(owned);
  } else {
    list.resize(size);
  }
}

}  // namespace dsb::describe::detail
