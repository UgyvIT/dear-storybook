#include "dsb/base/file_io.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <gtest/gtest.h>

#include "support/expected_access.h"
#include "support/temp_dir.h"

namespace dsb {
namespace {

using testing::TempDir;

TEST(FileIo, WritesAndReadsTextRoundTrip) {
  const TempDir dir;
  const auto path = dir.Path() / "a.txt";
  ASSERT_TRUE(WriteFileAtomic(path, std::string_view("line 1\nline 2\n")));
  const Expected<std::string> text = ReadTextFile(path);
  ASSERT_TRUE(text) << text.error().ToString();
  EXPECT_EQ(*text, "line 1\nline 2\n");
}

TEST(FileIo, WritesAndReadsBinaryRoundTrip) {
  const TempDir dir;
  const auto path = dir.Path() / "image.bin";
  const std::vector<std::uint8_t> bytes{0x89, 'P', 'N', 'G', 0x00, 0xFF, '\r', '\n'};
  ASSERT_TRUE(WriteFileAtomic(path, bytes));
  const auto read = ReadBinaryFile(path);
  ASSERT_TRUE(read);
  EXPECT_EQ(*read, bytes);
}

TEST(FileIo, CreatesMissingParentDirectories) {
  const TempDir dir;
  const auto path = dir.Path() / "deep" / "nested" / "file.txt";
  ASSERT_TRUE(WriteFileAtomic(path, std::string_view("x")));
  EXPECT_TRUE(std::filesystem::is_regular_file(path));
}

TEST(FileIo, ReplacesExistingFilesAndLeavesNoTemporaries) {
  const TempDir dir;
  const auto path = dir.Path() / "baseline.png";
  ASSERT_TRUE(WriteFileAtomic(path, std::string_view("old content")));
  ASSERT_TRUE(WriteFileAtomic(path, std::string_view("new")));
  EXPECT_EQ(testing::ValueOf(ReadTextFile(path)), "new");
  const auto entries = std::distance(std::filesystem::directory_iterator(dir.Path()),
                                     std::filesystem::directory_iterator());
  EXPECT_EQ(entries, 1);
}

// The permissions of a file made with `mode` once WriteFileAtomic has replaced it; nullopt
// where the file system does not keep the mode in the first place.
std::optional<std::filesystem::perms> PermissionsAfterReplacing(std::filesystem::perms mode) {
  const TempDir dir;
  const auto path = dir.Path() / "story.cpp";
  std::ofstream(path) << "old";
  std::filesystem::permissions(path, mode);
  if (std::filesystem::status(path).permissions() != mode
      || !WriteFileAtomic(path, std::string_view("new"))) {
    return std::nullopt;
  }
  return std::filesystem::status(path).permissions();
}

TEST(FileIo, AReplacedFileKeepsItsPermissions) {
  using std::filesystem::perms;
  const perms private_file = perms::owner_read | perms::owner_write;
  if (!PermissionsAfterReplacing(private_file)) {
    GTEST_SKIP() << "this file system does not keep POSIX permissions";
  }
  EXPECT_EQ(PermissionsAfterReplacing(private_file), private_file);
  const perms shared_script = perms::owner_all | perms::group_read | perms::group_write;
  EXPECT_EQ(PermissionsAfterReplacing(shared_script), shared_script);
}

TEST(FileIo, WritesThroughASymbolicLink) {
  const TempDir dir;
  const std::filesystem::path target = dir.Path() / "dotfiles" / "settings.json";
  ASSERT_TRUE(WriteFileAtomic(target, "old"));
  const std::filesystem::path link = dir.Path() / "settings.json";
  std::error_code error;
  std::filesystem::create_symlink(target, link, error);
  if (error) {
    GTEST_SKIP() << "symbolic links are not available: " << error.message();
  }
  ASSERT_TRUE(WriteFileAtomic(link, "new"));
  EXPECT_TRUE(std::filesystem::is_symlink(link));
  EXPECT_EQ(ReadTextFile(target).value_or(std::string()), "new");
}

TEST(FileIo, ReportsMissingFilesAsNotFound) {
  const TempDir dir;
  const auto missing = dir.Path() / "missing.json";
  const Expected<std::string> text = ReadTextFile(missing);
  ASSERT_FALSE(text);
  EXPECT_EQ(text.error().code, ErrorCode::kNotFound);
  EXPECT_EQ(text.error().context, missing.generic_string());
}

// A path that cannot even be looked up is not known to be missing: a baseline behind it would
// be reported as never accepted.
TEST(FileIo, ReportsAPathThatCannotBeLookedUpAsAnIoError) {
  const TempDir dir;
  const std::filesystem::path loop = dir.Path() / "loop.png";
  std::error_code error;
  std::filesystem::create_symlink(loop, loop, error);
  if (error) {
    GTEST_SKIP() << "symbolic links are not available: " << error.message();
  }
  const Expected<std::vector<std::uint8_t>> bytes = ReadBinaryFile(loop);
  ASSERT_FALSE(bytes);
  EXPECT_EQ(bytes.error().code, ErrorCode::kIo) << bytes.error().message;
  EXPECT_EQ(bytes.error().context, loop.generic_string());
}

TEST(FileIo, RefusesToReadADirectory) {
  const TempDir dir;
  const Expected<std::string> text = ReadTextFile(dir.Path());
  ASSERT_FALSE(text);
  EXPECT_EQ(text.error().code, ErrorCode::kIo);
  EXPECT_NE(text.error().message.find("directory"), std::string::npos) << text.error().message;
  EXPECT_FALSE(ReadBinaryFile(dir.Path()));
}

// A file there that this user may not read: the message says why, as the system puts it.
TEST(FileIo, SaysWhyAFileCannotBeOpened) {
  namespace fs = std::filesystem;
  const TempDir dir;
  const fs::path file = dir.Path() / "story.cpp";
  ASSERT_TRUE(WriteFileAtomic(file, std::string_view("x")));
  fs::permissions(file, fs::perms::none);
  const Expected<std::string> text = ReadTextFile(file);
  fs::permissions(file, fs::perms::owner_read | fs::perms::owner_write);
  if (text) {
    GTEST_SKIP() << "permissions do not restrict this user";
  }
  EXPECT_EQ(text.error().code, ErrorCode::kIo);
  EXPECT_EQ(text.error().message,
            "Cannot open file: " + std::make_error_code(std::errc::permission_denied).message());
  EXPECT_EQ(text.error().context, file.generic_string());
}

#ifdef __linux__
// A file that opens but cannot be read: this process's memory, from the unmapped address 0.
TEST(FileIo, SaysWhyAFileCannotBeRead) {
  const Expected<std::vector<std::uint8_t>> bytes = ReadBinaryFile("/proc/self/mem");
  ASSERT_FALSE(bytes);
  EXPECT_EQ(bytes.error().code, ErrorCode::kIo);
  EXPECT_EQ(bytes.error().message,
            "Cannot read file: " + std::make_error_code(std::errc::io_error).message());
}
#endif

TEST(FileIo, EnsureDirectoryIsIdempotentAndFailsOnFiles) {
  const TempDir dir;
  const auto sub = dir.Path() / "a" / "b";
  EXPECT_TRUE(EnsureDirectory(sub));
  EXPECT_TRUE(EnsureDirectory(sub));
  const auto file = dir.Path() / "file";
  ASSERT_TRUE(WriteFileAtomic(file, std::string_view("x")));
  const Expected<void> result = EnsureDirectory(file);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kIo);
}

TEST(FileIo, WriteFailsWhenTheParentIsAFile) {
  const TempDir dir;
  const auto blocker = dir.Path() / "blocker";
  ASSERT_TRUE(WriteFileAtomic(blocker, std::string_view("x")));
  EXPECT_FALSE(WriteFileAtomic(blocker / "child.txt", std::string_view("y")));
}

TEST(FileIo, WriteOverADirectoryFailsAndLeavesNoTemporary) {
  const TempDir dir;
  const auto folder = dir.Path() / "baseline.png";
  std::filesystem::create_directory(folder);
  const Expected<void> written = WriteFileAtomic(folder, std::string_view("x"));
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().code, ErrorCode::kIo);
  EXPECT_TRUE(std::filesystem::is_directory(folder));
  const auto entries = std::distance(std::filesystem::directory_iterator(dir.Path()),
                                     std::filesystem::directory_iterator());
  EXPECT_EQ(entries, 1) << "the temporary file is removed";
}

// Also through a path that ends in a separator, which names the directory as well.
TEST(FileIo, SaysThatADirectoryCannotBeWritten) {
  const TempDir dir;
  const std::string is_a_directory = std::make_error_code(std::errc::is_a_directory).message();
  for (const std::filesystem::path& path : {dir.Path(), dir.Path() / ""}) {
    const Expected<void> written = WriteFileAtomic(path, std::string_view("x"));
    ASSERT_FALSE(written) << path;
    EXPECT_NE(written.error().message.find(is_a_directory), std::string::npos)
        << written.error().message;
    EXPECT_EQ(written.error().context, path.generic_string());
  }
  EXPECT_TRUE(std::filesystem::is_empty(dir.Path()));
}

// A path that ends in a separator names a directory even before there is one: the write used to
// create it, and then fail to put a file in its place.
TEST(FileIo, MakesNoDirectoryForAPathThatNamesOne) {
  const TempDir dir;
  const std::filesystem::path path = dir.Path() / "out" / "new" / "";
  const Expected<void> written = WriteFileAtomic(path, std::string_view("x"));
  ASSERT_FALSE(written);
  EXPECT_NE(written.error().message.find(std::make_error_code(std::errc::is_a_directory).message()),
            std::string::npos)
      << written.error().message;
  EXPECT_TRUE(std::filesystem::is_empty(dir.Path()));
}

// A directory this user may not write in: the message says why, about the file asked for rather
// than the temporary one beside it that the write begins with.
TEST(FileIo, SaysWhyAFileCannotBeWritten) {
  namespace fs = std::filesystem;
  const TempDir dir;
  const fs::path locked = dir.Path() / "locked";
  fs::create_directory(locked);
  fs::permissions(locked, fs::perms::owner_read | fs::perms::owner_exec);
  const fs::path file = locked / "settings.json";
  const Expected<void> written = WriteFileAtomic(file, std::string_view("{}"));
  fs::permissions(locked, fs::perms::owner_all);
  if (written) {
    GTEST_SKIP() << "permissions do not restrict this user";
  }
  EXPECT_EQ(written.error().code, ErrorCode::kIo);
  EXPECT_EQ(written.error().message,
            "Cannot write file: " + std::make_error_code(std::errc::permission_denied).message());
  EXPECT_EQ(written.error().context, file.generic_string());
}

TEST(FileIo, TellsWhetherAFileOrADirectoryIsWritable) {
  namespace fs = std::filesystem;
  const TempDir dir;
  const fs::path file = dir.Path() / "story.cpp";
  ASSERT_TRUE(WriteFileAtomic(file, std::string_view("x")));
  EXPECT_TRUE(IsWritable(file));
  EXPECT_TRUE(IsWritable(dir.Path()));
  EXPECT_FALSE(IsWritable(dir.Path() / "missing.cpp"));
  fs::permissions(file, fs::perms::owner_read);
  fs::permissions(dir.Path(), fs::perms::owner_read | fs::perms::owner_exec);
  const bool restricted = !std::ofstream(file, std::ios::app).is_open();
  const bool file_writable = IsWritable(file);
  const bool directory_writable = IsWritable(dir.Path());
  fs::permissions(dir.Path(), fs::perms::owner_all);
  fs::permissions(file, fs::perms::owner_read | fs::perms::owner_write);
  if (!restricted) {
    GTEST_SKIP() << "permissions do not restrict this user";
  }
  EXPECT_FALSE(file_writable);
#ifndef _WIN32  // Windows cannot tell without trying
  EXPECT_FALSE(directory_writable);
#endif
  static_cast<void>(directory_writable);
}

}  // namespace
}  // namespace dsb
