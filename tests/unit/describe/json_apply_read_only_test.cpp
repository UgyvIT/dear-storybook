// Read-only fields in JSON args: a client may not change them, but may send back the values they
// have, as get_story's args hold every field.

#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/json_codec.h"
#include "dsb/describe/reflector.h"

#include "support/expected_access.h"
#include "support/field_at.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using dsb::testing::FieldAt;
using dsb::testing::ValueOf;
using sample::BadgeProps;

Json Parse(std::string_view text) {
  return ValueOf(ParseJson(text));
}

struct Row {
  int id = 0;
  std::string title;
};

template <class V>
void Describe(Row& r, V& v) {
  v.field("id", r.id).readonly();
  v.field("title", r.title);
}

struct RowsProps {
  std::vector<Row> rows{{.id = 7, .title = "a"}};
};

template <class V>
void Describe(RowsProps& p, V& v) {
  v.field("rows", p.rows);
}

struct Column {
  std::string title;
  float width = std::numeric_limits<float>::quiet_NaN();  // not measured yet
};

template <class V>
void Describe(Column& c, V& v) {
  v.field("title", c.title);
  v.field("width", c.width).readonly();
}

struct ColumnsProps {
  std::vector<Column> columns{{.title = "Name"}};
};

template <class V>
void Describe(ColumnsProps& p, V& v) {
  v.field("columns", p.columns);
}

struct Meta {
  int id = 0;
  std::string note;
};

template <class V>
void Describe(Meta& m, V& v) {
  v.field("id", m.id).readonly();
  v.field("note", m.note);
}

struct Entry {
  std::optional<Meta> meta;
};

template <class V>
void Describe(Entry& e, V& v) {
  v.field("meta", e.meta);
}

struct EntriesProps {
  std::vector<Entry> entries{{.meta = Meta{.id = 7, .note = "a"}}};
};

template <class V>
void Describe(EntriesProps& p, V& v) {
  v.field("entries", p.entries);
}

struct TagsProps {
  std::vector<int> tags{1, 2};
  std::optional<int> limit = 3;
};

template <class V>
void Describe(TagsProps& p, V& v) {
  v.field("tags", p.tags).readonly();
  v.field("limit", p.limit).readonly();
}

// The message ApplyJson fails with for `json` on fresh props; empty when it succeeds.
template <class Props>
std::string Refusal(std::string_view json) {
  Props props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  const Expected<void> result = ApplyJson(tree, Parse(json), buffers);
  return result ? std::string() : result.error().message;
}

TEST(ApplyJson, RejectsReadOnlyFields) {
  BadgeProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  FieldAt(tree, "/note").meta.read_only = true;
  const Expected<void> result = ApplyJson(tree, Parse(R"({"note":"x"})"), buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "'note' is read-only");
  EXPECT_EQ(result.error().context, "/note");
}

// The args of get_story hold every field, read-only ones too: sent back with one field changed,
// they used to be refused for the read-only ones.
TEST(ApplyJson, TakesReadOnlyFieldsBackWithTheValuesTheyHave) {
  BadgeProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  FieldAt(tree, "/note").meta.read_only = true;
  Json args = ToJson(tree);
  args["count"] = 5;
  ASSERT_TRUE(ApplyJson(tree, args, buffers));
  EXPECT_EQ(props.count, 5);
  EXPECT_EQ(props.note, "owned");
}

// A list is rebuilt from new elements: a read-only member keeps the value it had at that index,
// and a new element's takes the value a new element has.
TEST(ApplyJson, KeepsReadOnlyMembersOfListElementsThatComeBack) {
  RowsProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(
      ApplyJson(tree, Parse(R"({"rows":[{"id":7,"title":"b"},{"id":0,"title":"c"}]})"), buffers));
  ASSERT_EQ(props.rows.size(), 2U);
  EXPECT_EQ(props.rows[0].id, 7);
  EXPECT_EQ(props.rows[0].title, "b");
  EXPECT_EQ(props.rows[1].title, "c");
  EXPECT_EQ(Refusal<RowsProps>(R"({"rows":[{"id":8}]})"), "'id' is read-only");
  EXPECT_EQ(Refusal<RowsProps>(R"({"rows":[{"id":7},{"id":1}]})"), "'id' is read-only");
}

// A read-only member left out of an element that comes back keeps its value as well.
TEST(ApplyJson, KeepsReadOnlyMembersLeftOutOfListElements) {
  RowsProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"rows":[{"title":"b"},{"title":"c"}]})"), buffers));
  ASSERT_EQ(props.rows.size(), 2U);
  EXPECT_EQ(props.rows[0].id, 7);
  EXPECT_EQ(props.rows[0].title, "b");
  EXPECT_EQ(props.rows[1].id, 0);  // as a new element has it
}

// NaN equals nothing in IEEE 754: a read-only NaN was refused as changed where it came back as it
// was, and so was every change to a list of elements holding one, which restores it.
TEST(ApplyJson, KeepsReadOnlyNaNs) {
  ColumnsProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"columns":[{"title":"Size"}]})"), buffers));
  ASSERT_EQ(props.columns.size(), 1U);
  EXPECT_EQ(props.columns[0].title, "Size");
  EXPECT_TRUE(std::isnan(props.columns[0].width));
  EXPECT_TRUE(ApplyJson(tree, ToJson(tree), buffers));
}

// The optional of a rebuilt element is engaged anew: its read-only members, too, keep the values
// they had at that index. One left out used to fall back to its default.
TEST(ApplyJson, KeepsReadOnlyMembersOfOptionalsInListElements) {
  EntriesProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"entries":[{"meta":{"note":"b"}}]})"), buffers));
  ASSERT_EQ(props.entries.size(), 1U);
  ASSERT_TRUE(props.entries[0].meta.has_value());
  const Meta meta = props.entries[0].meta.value_or(Meta{});
  EXPECT_EQ(meta.id, 7);
  EXPECT_EQ(meta.note, "b");
  EXPECT_EQ(Refusal<EntriesProps>(R"({"entries":[{"meta":{"id":8}}]})"), "'id' is read-only");
}

// A read-only value may come back in any form its field reads, such as an enum's number or a
// colour without its alpha.
TEST(ApplyJson, TakesReadOnlyValuesBackInEveryFormTheyAreRead) {
  BadgeProps badge;
  ArgBuffers buffers;
  FieldTree tree = Reflect(badge, buffers);
  FieldAt(tree, "/tone").meta.read_only = true;
  EXPECT_TRUE(ApplyJson(tree, Parse(R"({"tone":1})"), buffers));  // Tone::Info
  EXPECT_EQ(Refusal<BadgeProps>(R"({"tone":2})"), "") << "only when read-only";
  const Expected<void> changed = ApplyJson(tree, Parse(R"({"tone":2})"), buffers);
  ASSERT_FALSE(changed);
  EXPECT_EQ(changed.error().message, "'tone' is read-only");
  EXPECT_EQ(badge.tone, sample::Tone::Info);

  sample::CardProps card;
  FieldTree card_tree = Reflect(card, buffers);
  FieldAt(card_tree, "/accent").meta.read_only = true;
  EXPECT_TRUE(ApplyJson(card_tree, Parse(R"({"accent":[0.42,0.55,1]})"), buffers));
  EXPECT_FALSE(ApplyJson(card_tree, Parse(R"({"accent":[0.42,0.55,1,0.5]})"), buffers));
}

// The props' own values coming back, as a structural edit of the controls sends them.
TEST(ApplyJson, SetsReadOnlyFieldsWhenTheValuesAreThePropsOwn) {
  BadgeProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  FieldAt(tree, "/note").meta.read_only = true;
  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"note":"x"})"), buffers, ReadOnly::kSet));
  EXPECT_EQ(props.note, "x");
}

// A read-only list or optional is compared as a whole: given back as it is, it is taken; given
// otherwise, even with the same elements in another order, it is refused.
TEST(ApplyJson, ComparesReadOnlyListsAndOptionalsAsAWhole) {
  EXPECT_EQ(Refusal<TagsProps>(R"({"tags":[1,2],"limit":3})"), "");
  EXPECT_EQ(Refusal<TagsProps>(R"({"tags":[2,1]})"), "'tags' is read-only");
  EXPECT_EQ(Refusal<TagsProps>(R"({"tags":[]})"), "'tags' is read-only");
  EXPECT_EQ(Refusal<TagsProps>(R"({"limit":null})"), "'limit' is read-only");
  EXPECT_EQ(Refusal<TagsProps>(R"({"limit":4})"), "'limit' is read-only");
}

}  // namespace
}  // namespace dsb::describe
