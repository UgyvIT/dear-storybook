#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>
#include <vector>

namespace dsb::harness {

/// Appends `item` to a log that keeps at most `max` items, oldest first. A full log first drops
/// its oldest quarter at once, so dropping costs amortized O(1); `dropped` counts what went.
template <typename T>
void AppendBounded(std::vector<T>& items, T item, std::size_t max, std::size_t& dropped) {
  if (items.size() >= max) {
    const std::size_t chunk = std::min(items.size(), std::max<std::size_t>(max / 4, 1));
    items.erase(items.begin(), std::next(items.begin(), static_cast<std::ptrdiff_t>(chunk)));
    dropped += chunk;
  }
  items.push_back(std::move(item));
}

}  // namespace dsb::harness
