#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace dsb::harness {

/// An event a story reported with Ctx::Action ("clicked", "toggled").
struct ActionRecord {
  std::string name;
  std::string payload;
  int frame = 0;
  double time = 0.0;  ///< Story time in seconds when it happened.

  bool operator==(const ActionRecord&) const = default;
};

/// The actions of one story session, oldest first. Bounded like LogCapture: beyond
/// kMaxEntries the oldest records are dropped, and Total() still counts them.
class ActionLog {
 public:
  static constexpr std::size_t kMaxEntries = 500;

  ActionLog() noexcept;

  void Add(ActionRecord record);
  [[nodiscard]] std::span<const ActionRecord> Entries() const noexcept { return records_; }
  /// Every action reported, dropped ones included.
  [[nodiscard]] std::size_t Total() const noexcept { return records_.size() + dropped_; }
  [[nodiscard]] std::size_t Dropped() const noexcept { return dropped_; }
  /// Names the run the records belong to: unique across logs in the process, and new at each
  /// Clear(). A reader that counts in Total() starts over when it changes.
  [[nodiscard]] std::uint64_t Run() const noexcept { return run_; }
  /// Forgets every record and starts a new run.
  void Clear() noexcept;

 private:
  std::vector<ActionRecord> records_;
  std::size_t dropped_ = 0;
  std::uint64_t run_;
};

}  // namespace dsb::harness
