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

#include <sys/stat.h>
#include <zip.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>

#include <gz/common/Console.hh>
#include <gz/common/Filesystem.hh>

#include "gz/fuel_tools/Zip.hh"

using namespace gz;
using namespace fuel_tools;

namespace {
/////////////////////////////////////////////////
/// \brief Check that an extraction target stays inside the destination
/// directory, preventing "zip-slip" path-traversal (CWE-22) writes from a
/// malicious archive entry (e.g. one named "../../../etc/foo").
/// \param[in] _root The directory entries are being extracted into.
/// \param[in] _target The exact path that will subsequently be created or
/// opened, already lexically normalized.
/// \param[in] _allowRoot True if _target may resolve to _root itself (e.g. a
/// directory entry such as "./"), false if _target must lie strictly inside
/// _root (e.g. a file entry).
/// \return True if _target lies inside _root (or is _root itself when
/// _allowRoot is true); false if either path cannot be resolved.
/// The existing part of each path is resolved with weakly_canonical, so a
/// pre-existing symlinked directory under _root that points outside it is
/// rejected. This is a check-then-use test: it does not guard against the
/// filesystem changing between this call and the write (TOCTOU).
bool isInsideDirectory(const std::string &_root, const std::string &_target,
    bool _allowRoot)
{
  namespace fs = std::filesystem;

  // Absolute, symlink-resolved, normalized form of _path; empty on failure.
  // Converting the string to fs::path can throw (e.g. on Windows when the
  // entry name contains bytes the active code page cannot represent), so
  // treat any exception as an unresolvable path.
  auto resolve = [](const std::string &_path)
  {
    try
    {
      std::error_code ec;
      fs::path p = fs::absolute(fs::path(_path), ec);
      if (!ec)
        p = fs::weakly_canonical(p, ec);
      if (ec)
      {
        gzerr << "Unable to resolve path [" << _path << "]: " << ec.message()
              << std::endl;
        return fs::path();
      }
      return p.lexically_normal();
    }
    catch (const std::exception &_e)
    {
      gzerr << "Unable to resolve path [" << _path << "]: " << _e.what()
            << std::endl;
      return fs::path();
    }
  };

  const fs::path root = resolve(_root);
  const fs::path target = resolve(_target);
  if (root.empty() || target.empty())
    return false;

  // lexically_relative yields a path beginning with ".." when target escapes
  // root, "." when target resolves to root itself, and an empty path when the
  // two have different root names (e.g. a different Windows drive).
  const fs::path rel = target.lexically_relative(root);
  if (rel.empty() || rel.begin()->string() == "..")
    return false;
  return _allowRoot || rel != ".";
}
}  // namespace

/////////////////////////////////////////////////
bool CompressFile(zip *_archive, const std::string &_file,
    const std::string &_entry)
{
  if (gz::common::isDirectory(_file))
  {
    if (zip_dir_add(_archive, _entry.c_str(), 0) < 0)
    {
      gzerr << "Error adding directory to zip: " << _file << std::endl;
      return false;
    }

    gz::common::DirIter endIt;
    for (gz::common::DirIter dirIt(_file); dirIt != endIt; ++dirIt)
    {
      std::string file = *dirIt;
      std::string entryName = gz::common::joinPaths(_entry,
          gz::common::basename(file));

      if (!CompressFile(_archive, file, entryName))
      {
        gzerr << "Error compressing file: " << file << std::endl;
      }
    }
  }
  else if (gz::common::isFile(_file))
  {
    std::ifstream in(_file.c_str(),
        std::ifstream::ate | std::ifstream::binary);
    auto end = in.tellg();

    zip_source* source = zip_source_file(_archive, _file.c_str(), 0, end);
    if (!source)
    {
      gzerr << "Error adding file to zip: " << _file << std::endl;
      return false;
    }

    if (zip_file_add(_archive, _entry.c_str(), source, 0)
        < 0)
    {
      gzerr << "Error adding file to zip: " << _file << std::endl;
      zip_source_free(source);
      return false;
    }
  }
  return true;
}

/////////////////////////////////////////////////
bool Zip::Compress(const std::string &_src, const std::string &_dst)
{
  if (!gz::common::exists(_src))
  {
    gzerr << "Directory does not exist: " << _src << std::endl;
    return false;
  }

  int err = 0;
  zip *archive = zip_open(_dst.c_str(), ZIP_CREATE, &err);
  if (!archive)
  {
    gzerr << "Error opening zip archive: '" << _dst << "'" << std::endl;
    return false;
  }

  std::string entry = gz::common::basename(_src);
  if (!CompressFile(archive, _src, entry))
  {
    gzerr << "Error compressing file: " << _src << std::endl;
    zip_close(archive);
    return false;
  }

  zip_close(archive);
  return true;
}

/////////////////////////////////////////////////
bool Zip::Extract(const std::string &_src,
    const std::string &_dst)
{
  if (!gz::common::exists(_src))
  {
    gzerr << "Source archive does not exist: " << _src << std::endl;
    return false;
  }

  int err;
  zip *archive = zip_open(_src.c_str(), 0, &err);
  if (!archive)
  {
    gzerr << "Error opening zip archive: '" << _src << "'" << std::endl;
    return false;
  }

  for (unsigned int i = 0; i < zip_get_num_entries(archive, 0); ++i)
  {
    struct zip_stat sb;
    if (zip_stat_index(archive, i, 0, &sb) != 0)
    {
      gzerr << "Error get stats on archive index: " << i << std::endl;
      continue;
    }

    if (!(sb.valid & ZIP_STAT_NAME) || !sb.name)
    {
      gzerr << "Archive entry at index " << i << " has no valid name"
            << std::endl;
      zip_close(archive);
      return false;
    }

    auto entryname = std::string(sb.name);
    common::changeFromUnixPath(entryname);
    // Check if the entryname contains a / at the end. if so it's a directory
    const auto pos = entryname.rfind(gz::common::separator(""));
    const bool isDir =
        pos != std::string::npos && pos == (entryname.size() - 1);

    // joinPaths leaves ".." in paths containing "://". Normalize so the
    // containment check and every filesystem call below see the same path:
    // the OS would otherwise resolve "missing/.." only after
    // createDirectories had created "missing", outside what was checked.
    std::string dst;
    std::string parentDir;
    bool hasFileName = false;
    try
    {
      const std::filesystem::path dstPath =
          std::filesystem::path(gz::common::joinPaths(_dst, entryname))
              .lexically_normal();
      parentDir = dstPath.parent_path().string();
      const auto entryFile = std::filesystem::path(entryname).filename();
      const auto dstFile = dstPath.filename();
      hasFileName = !entryFile.empty() && entryFile != "." &&
          entryFile != ".." && !dstFile.empty() && dstFile != "." &&
          dstFile != "..";
      dst = dstPath.string();
    }
    catch (const std::exception &)
    {
      // Left empty and rejected below, like isInsideDirectory does.
      dst.clear();
    }

    // Reject entries whose normalized path or resolved symlinks land outside
    // _dst (or file entries that resolve to _dst itself). Abort the whole
    // extraction; entries already written are left on disk.
    if (dst.empty() || !isInsideDirectory(_dst, dst, isDir))
    {
      gzerr << "Refusing to extract archive entry [" << sb.name << "] to ["
            << dst << "]: path escapes the extraction directory [" << _dst
            << "]" << std::endl;
      zip_close(archive);
      return false;
    }

    if (isDir)
    {
      if (!gz::common::createDirectories(dst))
      {
        gzerr << "Error creating directory [" << dst << "]. "
               << "Do you have the right permissions?" << std::endl;
        zip_close(archive);
        return false;
      }
      continue;
    }

    if (!hasFileName)
    {
      gzerr << "Refusing to extract archive entry [" << sb.name << "] to ["
            << dst << "]: target does not name a file" << std::endl;
      zip_close(archive);
      return false;
    }

    // weakly_canonical cannot resolve a dangling symlink, and opening one
    // creates its target wherever it points. Never write through a symlink.
    std::error_code ec;
    if (std::filesystem::is_symlink(std::filesystem::symlink_status(dst, ec)))
    {
      gzerr << "Refusing to extract archive entry [" << sb.name
            << "] through symlink [" << dst << "]" << std::endl;
      zip_close(archive);
      return false;
    }

    // Archives are not required to contain an entry for every parent
    // directory, so make sure it exists before opening the file. dst was
    // checked above to lie strictly inside _dst, so its parent is _dst or
    // lies inside it (empty when _dst is "." and dst is a bare filename).
    if (!parentDir.empty() && !gz::common::isDirectory(parentDir) &&
        !gz::common::createDirectories(parentDir))
    {
      gzerr << "Error creating directory [" << parentDir << "]. "
             << "Do you have the right permissions?" << std::endl;
      zip_close(archive);
      return false;
    }

    // Create and write the files.
    zip_file * zf = zip_fopen_index(archive, i, 0);
    if (!zf)
    {
      gzerr << "Error opening: " << sb.name << std::endl;
      continue;
    }

    // Stream in fixed-size chunks rather than allocating sb.size bytes up
    // front: the size comes from the untrusted archive header. Open in binary
    // mode so Windows does not translate '\n' to "\r\n".
    std::ofstream file(dst, std::ios::binary);
    std::array<char, 8192> buf;
    zip_int64_t len = 0;
    while (file && (len = zip_fread(zf, buf.data(), buf.size())) > 0)
      file.write(buf.data(), len);
    // close() flushes the buffered tail, so check for write errors after it.
    file.close();

    // Reading to the end runs libzip's CRC check; a corrupt or truncated
    // entry must not be reported as a successful extraction.
    if (len < 0)
    {
      gzerr << "Error reading " << sb.name << ": " << zip_file_strerror(zf)
            << std::endl;
      zip_fclose(zf);
      zip_close(archive);
      return false;
    }

    if (file.fail())
    {
      gzerr << "Failed to write file [" << dst << "]" << std::endl;
      zip_fclose(zf);
      zip_close(archive);
      return false;
    }

    gzdbg << "Created file [" << dst << "]" << std::endl;
    zip_fclose(zf);
  }

  if (zip_close(archive) < 0)
  {
    gzerr << "Error closing zip archive" << std::endl;
    return false;
  }

  return true;
}
