/*
 * Copyright (C) 2017 Open Source Robotics Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
*/

// All these helper functions have been copied from
// https://github.com/gazebosim/gz-common/raw/ign-common3/src/Filesystem_TEST.cc

#ifndef _WIN32
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <string>

/////////////////////////////////////////////////
bool createAndSwitchToTempDir(std::string &_newTempPath)
{
  std::string tmppath;
  const char *tmp = getenv("TMPDIR");
  if (tmp)
  {
    tmppath = std::string(tmp);
  }
  else
  {
    tmppath = std::string("/tmp");
  }

  tmppath += "/XXXXXX";

  char *dtemp = mkdtemp(const_cast<char *>(tmppath.c_str()));
  if (dtemp == nullptr)
  {
    return false;
  }
  if (chdir(dtemp) < 0)
  {
    return false;
  }

  char resolved[PATH_MAX];
  if (realpath(dtemp, resolved) == nullptr)
  {
    return false;
  }

  _newTempPath = std::string(resolved);

  return true;
}

/////////////////////////////////////////////////
bool createNewEmptyFile(const std::string &_filename)
{
  int fd = open(_filename.c_str(), O_RDWR | O_CREAT, 0644);
  if (fd < 0)
  {
    return false;
  }

  close(fd);

  return true;
}

#else
#include <windows.h>
#include <winnt.h>
#include <time.h>
#include <cstdint>
#include <string>  // NOLINT

/////////////////////////////////////////////////
bool createAndSwitchToTempDir(std::string &_newTempPath)
{
  char tempPath[MAX_PATH + 1];
  DWORD pathLen = ::GetTempPathA(MAX_PATH, tempPath);
  if (pathLen >= MAX_PATH || pathLen <= 0)
  {
    return false;
  }
  std::string pathToCreate(tempPath);
  srand(static_cast<uint32_t>(time(nullptr)));

  for (int count = 0; count < 50; ++count)
  {
    // Try creating a new temporary directory with a randomly generated name.
    // If the one we chose exists, keep trying another path name until we reach
    // some limit.
    std::string newDirName;
    newDirName.append(std::to_string(::GetCurrentProcessId()));
    newDirName.push_back('_');
    // On Windows, rand_r() doesn't exist as an alternative to rand(), so the
    // cpplint warning is spurious.  This program is not multi-threaded, so
    // it is safe to suppress the threadsafe_fn warning here.
    newDirName.append(
       std::to_string(rand()    // NOLINT(runtime/threadsafe_fn)
                      % ((int16_t)0x7fff)));

    pathToCreate += newDirName;
    if (::CreateDirectoryA(pathToCreate.c_str(), nullptr))
    {
      _newTempPath = pathToCreate;
      return ::SetCurrentDirectoryA(_newTempPath.c_str()) != 0;
    }
  }

  return false;
}

/////////////////////////////////////////////////
bool createNewEmptyFile(const std::string &_filename)
{
  return ::CreateFileA(_filename.c_str(),
                       FILE_READ_DATA,
                       FILE_SHARE_READ,
                       nullptr,
                       OPEN_ALWAYS,
                       0,
                       nullptr) != INVALID_HANDLE_VALUE;
}

#endif

#include <gtest/gtest.h>
#include <zip.h>

#include <fstream>
#include <utility>
#include <vector>

#include <gz/common/Console.hh>
#include <gz/common/Filesystem.hh>
#include "gz/fuel_tools/Zip.hh"

using namespace gz;
using namespace fuel_tools;

namespace {
/////////////////////////////////////////////////
/// \brief Helper to craft a zip archive with arbitrary raw entry names.
/// Directory entries end with '/'.
/// \param[in] _nameEncoding libzip flag describing the entry name encoding.
/// Use ZIP_FL_ENC_RAW to store names that are not valid UTF-8.
bool createRawZip(const std::string &_zipPath,
    const std::vector<std::pair<std::string, std::string>> &_entries,
    zip_flags_t _nameEncoding = ZIP_FL_ENC_UTF_8)
{
  int err = 0;
  zip *archive = zip_open(_zipPath.c_str(), ZIP_CREATE | ZIP_TRUNCATE, &err);
  if (!archive)
    return false;

  for (const auto &[name, content] : _entries)
  {
    if (!name.empty() && name.back() == '/')
    {
      if (zip_dir_add(archive, name.c_str(), _nameEncoding) < 0)
      {
        zip_discard(archive);
        return false;
      }
    }
    else
    {
      zip_source_t *src = zip_source_buffer(
          archive, content.data(), content.size(), 0);
      if (!src || zip_file_add(archive, name.c_str(), src,
                               _nameEncoding) < 0)
      {
        if (src)
          zip_source_free(src);
        zip_discard(archive);
        return false;
      }
    }
  }

  return zip_close(archive) == 0;
}
}  // namespace

/////////////////////////////////////////////////
class ZipTest : public ::testing::Test
{
  public: void SetUp() override
  {
    gz::common::Console::SetVerbosity(4);
  }
};

/////////////////////////////////////////////////
/// \brief Test basic API
TEST_F(ZipTest, API)
{
  // Extract invalid paths
  EXPECT_FALSE(Zip::Extract("", ""));
  EXPECT_FALSE(Zip::Extract("aaa.zip", "/tmp"));

  // Compress invalid paths
  EXPECT_FALSE(Zip::Extract("", ""));
  EXPECT_FALSE(Zip::Compress("aaa", "aaa.zip"));
}

/////////////////////////////////////////////////
/// \brief Test compress and extract
TEST_F(ZipTest, CompressAndExtract)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));
  auto d = gz::common::joinPaths(newTempDir, "d1", "d2");
  ASSERT_TRUE(gz::common::createDirectories(d));
  auto f = gz::common::joinPaths(d, "new_file");
  ASSERT_TRUE(createNewEmptyFile(f));
  EXPECT_TRUE(gz::common::exists(f));

  // Compress.
  auto d1 = gz::common::joinPaths(newTempDir, "d1");
  auto zipOutFile = gz::common::joinPaths(newTempDir, "new_file.zip");
  EXPECT_TRUE(Zip::Compress(d1, zipOutFile));
  EXPECT_TRUE(gz::common::exists(zipOutFile));

  // Extract.
  auto extractOutDir = gz::common::joinPaths(newTempDir, "extract");
  EXPECT_TRUE(Zip::Extract(zipOutFile, extractOutDir));
  auto extractOutFile =
    gz::common::joinPaths(extractOutDir, "d1", "d2", "new_file");
  EXPECT_TRUE(gz::common::exists(extractOutFile));

  // Clean.
  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief Test that Zip::Extract rejects path traversal (zip-slip) entries.
TEST_F(ZipTest, ExtractRejectsPathTraversal)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto extractDir = gz::common::joinPaths(newTempDir, "extract");
  ASSERT_TRUE(gz::common::createDirectories(extractDir));

  // 1. Direct parent traversal file entry.
  {
    auto zipPath = gz::common::joinPaths(newTempDir, "traversal.zip");
    ASSERT_TRUE(createRawZip(zipPath, {
      {"../escaped.txt", "pwned"},
    }));
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
    EXPECT_FALSE(gz::common::exists(
        gz::common::joinPaths(newTempDir, "escaped.txt")));
  }

  // 2. Nested traversal (enters subdir then climbs out).
  {
    auto zipPath = gz::common::joinPaths(newTempDir, "nested_traversal.zip");
    ASSERT_TRUE(createRawZip(zipPath, {
      {"sub/", ""},
      {"sub/../../escaped_nested.txt", "pwned"},
    }));
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
    EXPECT_FALSE(gz::common::exists(
        gz::common::joinPaths(newTempDir, "escaped_nested.txt")));
  }

  // 3. Traversal directory entry.
  {
    auto zipPath = gz::common::joinPaths(newTempDir, "dir_traversal.zip");
    ASSERT_TRUE(createRawZip(zipPath, {
      {"../escaped_dir/", ""},
    }));
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
    EXPECT_FALSE(gz::common::exists(
        gz::common::joinPaths(newTempDir, "escaped_dir")));
  }

  // 4. Sibling directory sharing the destination path prefix.
  {
    auto siblingDir = gz::common::joinPaths(newTempDir, "extract_sibling");
    ASSERT_TRUE(gz::common::createDirectories(siblingDir));
    auto zipPath = gz::common::joinPaths(newTempDir, "sibling_traversal.zip");
    ASSERT_TRUE(createRawZip(zipPath, {
      {"../extract_sibling/escaped.txt", "pwned"},
    }));
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
    EXPECT_FALSE(gz::common::exists(
        gz::common::joinPaths(siblingDir, "escaped.txt")));
  }

  // 5. Deep parent traversal.
  {
    const std::string entry =
        "../../../../../../../../tmp/gz_zipslip_deep_test.txt";
    auto zipPath = gz::common::joinPaths(newTempDir, "deep_traversal.zip");
    ASSERT_TRUE(createRawZip(zipPath, {{entry, "pwned"}}));
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
    // Where the entry would land if the check were missing.
    EXPECT_FALSE(gz::common::exists(gz::common::joinPaths(extractDir, entry)));
  }

  // 6. Absolute path entry must never write outside extractDir.
  {
    auto escapedAbs = gz::common::joinPaths(newTempDir, "escaped_abs.txt");
    auto zipPath = gz::common::joinPaths(newTempDir, "abs_entry.zip");
    ASSERT_TRUE(createRawZip(zipPath, {
      {escapedAbs, "pwned"},
    }));
    // joinPaths strips the leading separator on POSIX, re-rooting the entry
    // under extractDir instead of rejecting it, so the return value is
    // platform dependent; only assert nothing was written at escapedAbs.
    Zip::Extract(zipPath, extractDir);
    EXPECT_FALSE(gz::common::exists(escapedAbs));
  }

  gz::common::removeAll(newTempDir);
}

#ifndef _WIN32
/////////////////////////////////////////////////
/// \brief Test that Zip::Extract rejects writes through a symlinked parent
/// pointing outside the destination directory.
TEST_F(ZipTest, ExtractRejectsSymlinkEscape)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto extractDir = gz::common::joinPaths(newTempDir, "extract");
  auto outsideDir = gz::common::joinPaths(newTempDir, "outside");
  ASSERT_TRUE(gz::common::createDirectories(extractDir));
  ASSERT_TRUE(gz::common::createDirectories(outsideDir));

  auto linkPath = gz::common::joinPaths(extractDir, "escape_link");
  ASSERT_EQ(0, symlink(outsideDir.c_str(), linkPath.c_str()));

  auto zipPath = gz::common::joinPaths(newTempDir, "symlink_escape.zip");
  ASSERT_TRUE(createRawZip(zipPath, {
    {"escape_link/escaped.txt", "pwned"},
  }));

  EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
  EXPECT_FALSE(gz::common::exists(
      gz::common::joinPaths(outsideDir, "escaped.txt")));

  // A dangling symlink as the entry itself: weakly_canonical cannot resolve
  // it, and opening it would create its target outside extractDir.
  auto outsideFile = gz::common::joinPaths(outsideDir, "created.txt");
  ASSERT_EQ(0, symlink(outsideFile.c_str(),
      gz::common::joinPaths(extractDir, "model.sdf").c_str()));
  ASSERT_TRUE(createRawZip(zipPath, {{"model.sdf", "pwned"}}));
  EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
  EXPECT_FALSE(gz::common::exists(outsideFile));

  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief Test that ".." after a directory that does not exist yet cannot
/// bypass the containment check. Such a path only resolves once Extract has
/// created that directory, so the check must see the normalized path that
/// is written. gz-common's joinPaths skips normalization when a path
/// contains "://", and ign-common4's never normalizes, so each case uses
/// both spellings and a different missing directory.
TEST_F(ZipTest, ExtractRejectsDotDotThroughMissingDirectory)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto extractDir = gz::common::joinPaths(newTempDir, "extract");
  auto outsideDir = gz::common::joinPaths(newTempDir, "outside");
  ASSERT_TRUE(gz::common::createDirectories(extractDir));
  ASSERT_TRUE(gz::common::createDirectories(outsideDir));
  ASSERT_EQ(0, symlink(outsideDir.c_str(),
      gz::common::joinPaths(extractDir, "escape_link").c_str()));
  auto outsideFile = gz::common::joinPaths(outsideDir, "target.txt");
  {
    std::ofstream(outsideFile) << "original";
  }
  ASSERT_EQ(0, symlink(outsideFile.c_str(),
      gz::common::joinPaths(extractDir, "model.sdf").c_str()));

  auto zipPath = gz::common::joinPaths(newTempDir, "dotdot.zip");
  // {missing directory name, separator before ".."}
  for (const auto &[dir, sep] :
       std::vector<std::pair<std::string, std::string>>{
         {"sub", "/"}, {"url", "://"}})
  {
    // File and directory through a symlinked directory pointing outside.
    ASSERT_TRUE(createRawZip(zipPath, {
      {dir + "1" + sep + "../escape_link/escaped.txt", "pwned"}}));
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
    ASSERT_TRUE(createRawZip(zipPath, {
      {dir + "2" + sep + "../escape_link/newdir/", ""}}));
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir));

    // File symlink pointing outside.
    ASSERT_TRUE(createRawZip(zipPath, {
      {dir + "3" + sep + "../model.sdf", "pwned"}}));
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir));

    // No symlink: the entry lands inside extractDir, but the directories on
    // the way out and back in must not be created.
    ASSERT_TRUE(createRawZip(zipPath, {
      {"../evil_" + dir + "/x" + sep + "../../extract/ok.txt", "ok"}}));
    EXPECT_TRUE(Zip::Extract(zipPath, extractDir));
    EXPECT_TRUE(gz::common::isFile(
        gz::common::joinPaths(extractDir, "ok.txt")));
    EXPECT_FALSE(gz::common::exists(
        gz::common::joinPaths(newTempDir, "evil_" + dir)));
  }

  EXPECT_FALSE(gz::common::exists(
      gz::common::joinPaths(outsideDir, "escaped.txt")));
  EXPECT_FALSE(gz::common::exists(
      gz::common::joinPaths(outsideDir, "newdir")));
  std::ifstream target(outsideFile);
  std::string content((std::istreambuf_iterator<char>(target)),
                      std::istreambuf_iterator<char>());
  EXPECT_EQ("original", content);

  gz::common::removeAll(newTempDir);
}
#endif

/////////////////////////////////////////////////
/// \brief Test that an entry failing libzip's CRC check fails the extraction.
TEST_F(ZipTest, ExtractRejectsCorruptEntry)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto zipPath = gz::common::joinPaths(newTempDir, "corrupt.zip");
  ASSERT_TRUE(createRawZip(zipPath, {{"data.txt", "some content"}}));

  // Flip the CRC-32 stored in the central directory entry (offset 16 from
  // its "PK\1\2" signature); libzip reports the mismatch at end of read.
  {
    std::fstream f(zipPath, std::ios::in | std::ios::out | std::ios::binary);
    std::string raw((std::istreambuf_iterator<char>(f)),
                    std::istreambuf_iterator<char>());
    auto pos = raw.find(std::string("PK\x01\x02", 4));
    ASSERT_NE(std::string::npos, pos);
    f.seekp(pos + 16);
    f.put(static_cast<char>(raw[pos + 16] ^ 0xFF));
  }

  auto extractDir = gz::common::joinPaths(newTempDir, "out");
  ASSERT_TRUE(gz::common::createDirectories(extractDir));
  EXPECT_FALSE(Zip::Extract(zipPath, extractDir));

  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief Test multi-chunk binary streaming and trailing-slash destination.
TEST_F(ZipTest, ExtractBinaryStreamingAndTrailingSlash)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  // Payload spans several read chunks and contains every byte value (incl.
  // NUL, CR, LF), so a single-read truncation or text-mode newline
  // translation would corrupt it.
  std::string payload;
  payload.reserve(20000);
  for (int i = 0; i < 20000; ++i)
    payload.push_back(static_cast<char>(i % 256));

  auto zipPath = gz::common::joinPaths(newTempDir, "binary.zip");
  ASSERT_TRUE(createRawZip(zipPath, {
    {"sub/", ""},
    {"sub/data.bin", payload},
  }));

  // Destination does not exist yet and has a trailing separator.
  auto extractDir = gz::common::joinPaths(newTempDir, "out") +
                    gz::common::separator("");
  EXPECT_TRUE(Zip::Extract(zipPath, extractDir));

  auto extractedFile = gz::common::joinPaths(extractDir, "sub", "data.bin");
  ASSERT_TRUE(gz::common::exists(extractedFile));

  std::ifstream in(extractedFile, std::ios::binary);
  std::string actual((std::istreambuf_iterator<char>(in)),
                     std::istreambuf_iterator<char>());
  EXPECT_EQ(payload, actual);

  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief Archives are not required to contain an entry for every parent
/// directory; Extract must create the missing ones itself.
TEST_F(ZipTest, ExtractCreatesMissingParentDirectories)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto zipPath = gz::common::joinPaths(newTempDir, "no_dir_entries.zip");
  ASSERT_TRUE(createRawZip(zipPath, {
    {"top.txt", "top"},
    {"a/b/c/deep.txt", "deep"},
  }));

  auto extractDir = gz::common::joinPaths(newTempDir, "out");
  ASSERT_TRUE(gz::common::createDirectories(extractDir));
  EXPECT_TRUE(Zip::Extract(zipPath, extractDir));

  auto deepFile = gz::common::joinPaths(extractDir, "a", "b", "c", "deep.txt");
  ASSERT_TRUE(gz::common::isFile(deepFile));
  std::ifstream in(deepFile, std::ios::binary);
  std::string actual((std::istreambuf_iterator<char>(in)),
                     std::istreambuf_iterator<char>());
  EXPECT_EQ("deep", actual);
  EXPECT_TRUE(gz::common::isFile(gz::common::joinPaths(extractDir, "top.txt")));

  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief A file that cannot be opened for writing must fail the extraction
/// and stop processing the remaining entries.
TEST_F(ZipTest, ExtractFailsWhenFileCannotBeWritten)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto zipPath = gz::common::joinPaths(newTempDir, "write_error.zip");
  ASSERT_TRUE(createRawZip(zipPath, {
    {"blocked.txt", "content"},
    {"after.txt", "content"},
  }));

  auto extractDir = gz::common::joinPaths(newTempDir, "out");
  // A directory where the file should go makes opening it for write fail,
  // independent of platform or user privileges.
  ASSERT_TRUE(gz::common::createDirectories(
      gz::common::joinPaths(extractDir, "blocked.txt")));

  EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
  EXPECT_FALSE(gz::common::exists(
      gz::common::joinPaths(extractDir, "after.txt")));

  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief A parent directory that cannot be created (a regular file is in
/// the way) must fail the extraction.
TEST_F(ZipTest, ExtractFailsWhenParentDirectoryCannotBeCreated)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto zipPath = gz::common::joinPaths(newTempDir, "parent_error.zip");
  ASSERT_TRUE(createRawZip(zipPath, {
    {"blocker/file.txt", "content"},
  }));

  auto extractDir = gz::common::joinPaths(newTempDir, "out");
  ASSERT_TRUE(gz::common::createDirectories(extractDir));
  {
    std::ofstream blocker(gz::common::joinPaths(extractDir, "blocker"));
    blocker << "not a directory";
  }

  EXPECT_FALSE(Zip::Extract(zipPath, extractDir));
  EXPECT_TRUE(gz::common::isFile(gz::common::joinPaths(extractDir, "blocker")));

  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief Entry names that are not valid UTF-8 must never make Extract
/// throw. On Windows converting such a name to a path can throw; the entry
/// must then be rejected instead. On POSIX the bytes are a valid file name.
TEST_F(ZipTest, ExtractDoesNotThrowOnInvalidEntryName)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto zipPath = gz::common::joinPaths(newTempDir, "bad_name.zip");
  ASSERT_TRUE(createRawZip(zipPath, {
    {std::string("bad_\xff\xfe_name.txt"), "content"},
  }, ZIP_FL_ENC_RAW));

  auto extractDir = gz::common::joinPaths(newTempDir, "out");
  ASSERT_TRUE(gz::common::createDirectories(extractDir));

  bool result = false;
  EXPECT_NO_THROW(result = Zip::Extract(zipPath, extractDir));
#ifdef _WIN32
  (void)result;
#else
  EXPECT_TRUE(result);
#endif

  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief Extracting into "." or "./" must write top-level files rather than
/// creating a directory with the file's name via common::parentPath.
TEST_F(ZipTest, ExtractToCurrentDirectory)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto zipPath = gz::common::joinPaths(newTempDir, "dot_dst.zip");
  ASSERT_TRUE(createRawZip(zipPath, {
    {"top.txt", "top content"},
    {".hidden", "dotfile"},
    {"..prefixed", "twodot"},
    {"sub/nested.txt", "nested"},
  }));

  const std::vector<std::pair<std::string, std::string>> cases = {
    {"dot", "."},
    {"dot_sep", "." + gz::common::separator("")},
  };
  for (const auto &[sub, dstArg] : cases)
  {
    auto workDir = gz::common::joinPaths(newTempDir, sub);
    ASSERT_TRUE(gz::common::createDirectories(workDir));
    ASSERT_TRUE(gz::common::chdir(workDir));

    EXPECT_TRUE(Zip::Extract(zipPath, dstArg)) << dstArg;
    EXPECT_TRUE(gz::common::isFile("top.txt")) << dstArg;
    EXPECT_FALSE(gz::common::isDirectory("top.txt")) << dstArg;
    EXPECT_TRUE(gz::common::isFile(".hidden")) << dstArg;
    EXPECT_TRUE(gz::common::isFile("..prefixed")) << dstArg;
    EXPECT_TRUE(gz::common::isFile(
        gz::common::joinPaths("sub", "nested.txt"))) << dstArg;

    std::ifstream in("top.txt", std::ios::binary);
    std::string content((std::istreambuf_iterator<char>(in)),
                        std::istreambuf_iterator<char>());
    EXPECT_EQ("top content", content) << dstArg;

    ASSERT_TRUE(gz::common::chdir(newTempDir));
  }

  gz::common::removeAll(newTempDir);
}

/////////////////////////////////////////////////
/// \brief Non-directory entries that resolve to the destination directory
/// itself or end in "."/".." must be rejected without creating parent
/// directories or writing a regular file at the destination path.
TEST_F(ZipTest, ExtractRejectsFileEntriesTargetingRootOrDot)
{
  std::string newTempDir;
  ASSERT_TRUE(createAndSwitchToTempDir(newTempDir));

  auto zipPath = gz::common::joinPaths(newTempDir, "non_file.zip");
  auto newParent = gz::common::joinPaths(newTempDir, "newparent");
  auto extractDir = gz::common::joinPaths(newParent, "extract");

  const std::vector<std::string> badEntries = {
    "../extract",
    ".",
    "sub/..",
    "",
    "sub/.",
    "a/b/..",
  };
  for (const auto &entry : badEntries)
  {
    ASSERT_TRUE(createRawZip(zipPath, {{entry, "pwned"}})) << entry;
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir)) << entry;
    EXPECT_FALSE(gz::common::exists(newParent)) << entry;
  }

  // A directory entry resolving to _dst itself is still allowed.
  ASSERT_TRUE(createRawZip(zipPath, {{"./", ""}}));
  EXPECT_TRUE(Zip::Extract(zipPath, extractDir));
  EXPECT_TRUE(gz::common::isDirectory(extractDir));
  EXPECT_TRUE(Zip::Extract(zipPath, extractDir));

  // With extractDir already existing, non-file dot entries must still fail
  // without creating intermediate directories.
  for (const auto &entry : std::vector<std::string>{"sub/.", "a/b/.."})
  {
    ASSERT_TRUE(createRawZip(zipPath, {{entry, "pwned"}})) << entry;
    EXPECT_FALSE(Zip::Extract(zipPath, extractDir)) << entry;
  }
  EXPECT_FALSE(gz::common::exists(gz::common::joinPaths(extractDir, "sub")));
  EXPECT_FALSE(gz::common::exists(gz::common::joinPaths(extractDir, "a")));

  gz::common::removeAll(newTempDir);
}
