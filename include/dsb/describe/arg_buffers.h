#pragma once

#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace dsb::describe {

/// Storage owned by the workbench for props members that only view their data:
/// std::string_view, const char* and std::span<const T>.
///
/// Component props are cheap, non-owning aggregates. When the workbench writes such a member
/// (from a control, JSON args or an edge case), the new data is kept here, keyed by the
/// member's address, and the member is re-pointed at it. Buffers live as long as the props
/// instance; Clear() is called when the instance is reset to its defaults.
class ArgBuffers {
 public:
  ArgBuffers() = default;
  ArgBuffers(const ArgBuffers&) = delete;
  ArgBuffers& operator=(const ArgBuffers&) = delete;
  ArgBuffers(ArgBuffers&&) noexcept = default;
  ArgBuffers& operator=(ArgBuffers&&) noexcept = default;
  ~ArgBuffers() = default;

  /// Stores `text` for the member at `member_address` and returns a view of the stored copy.
  /// The view stays valid until the same member is stored again or Clear() is called.
  std::string_view StoreString(const void* member_address, std::string text);

  /// Like StoreString, returning a null-terminated pointer for `const char*` members.
  const char* StoreCString(const void* member_address, std::string text);

  /// A vector owned for the span member at `member_address`, created empty on first use.
  template <class T>
  std::vector<T>& VectorFor(const void* member_address) {
    VectorSlot& slot = vectors_[member_address];
    if (slot.type_tag != &kTypeTag<T> || !slot.storage) {
      slot.storage = std::make_shared<std::vector<T>>();
      slot.type_tag = &kTypeTag<T>;
    }
    return *static_cast<std::vector<T>*>(slot.storage.get());
  }

  /// True if a vector is owned for the member at `member_address`.
  [[nodiscard]] bool HasVector(const void* member_address) const {
    return vectors_.contains(member_address);
  }

  /// Drops every buffer. Members still pointing into them must be reset first.
  void Clear() noexcept;

  [[nodiscard]] std::size_t StringCount() const noexcept { return strings_.size(); }

 private:
  template <class T>
  static constexpr char kTypeTag = 0;

  struct VectorSlot {
    const void* type_tag = nullptr;
    std::shared_ptr<void> storage;  // std::vector<T>, deleted with its real type
  };

  std::map<const void*, std::unique_ptr<std::string>> strings_;
  std::map<const void*, VectorSlot> vectors_;
};

}  // namespace dsb::describe
