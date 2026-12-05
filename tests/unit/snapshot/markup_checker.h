#pragma once

#include <string_view>

#include <gtest/gtest.h>

namespace dsb::testing {

/// The markup rules IsWellFormed applies.
enum class MarkupDialect {
  kXml,  ///< XML 1.0: an optional XML declaration, one root element, every element closed.
  /// The HTML the reports write: a leading <!DOCTYPE html>, void elements (meta, img, input,
  /// br, hr, link) without end tags, and <script> and <style> holding raw text.
  kHtml,
};

/// Checks that `text` is well-formed markup, which no parser in the test dependencies would
/// otherwise prove: valid UTF-8 without the control characters XML forbids; a single root
/// element; elements closed in order; attribute values quoted, unique and free of '<'; '&'
/// only in references (&amp; &lt; &gt; &quot; &apos; &#N; &#xN;); and no '<' that does not
/// start a tag or comment. A failure names the line and column of the first problem.
[[nodiscard]] ::testing::AssertionResult IsWellFormed(std::string_view text, MarkupDialect dialect);

}  // namespace dsb::testing
