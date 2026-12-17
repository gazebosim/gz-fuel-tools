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

#include <gtest/gtest.h>

#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <gz/common/Console.hh>
#include <gz/common/Filesystem.hh>
#include <gz/utilities/ExtraTestMacros.hh>

#include "gz/fuel_tools/ClientConfig.hh"
#include "gz/fuel_tools/Helpers.hh"
#include "gz/fuel_tools/LocalCache.hh"
#include "gz/fuel_tools/WorldIdentifier.hh"
#include "gz/fuel_tools/Zip.hh"

#include "test/test_config.h"

#ifdef _WIN32
#include <direct.h>
#define ChangeDirectory _chdir
#else
#include <unistd.h>
#define ChangeDirectory chdir
#endif

using namespace ignition;
using namespace fuel_tools;

/// \brief Creates a directory structure in the build directory with 6 models
void createLocal6Models(ClientConfig &_conf)
{
  igndbg << "Creating 6 local models in [" << common::cwd() << "]" << std::endl;

  auto serverPath = common::joinPaths("test_cache", "localhost:8001");
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "alice", "models", "am1", "2")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "alice", "models", "am2", "1")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "bob", "models", "bm1", "1")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "bob", "models", "bm2", "2")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "trudy", "models", "tm1", "3")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "trudy", "models", "tm2", "2")));

  std::ofstream fout(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      std::ofstream::trunc);
  fout << "<?xml version=\"1.0\"?>";
  fout.flush();
  fout.close();

  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      common::joinPaths(serverPath,
      "alice", "models", "am2", "1", "model.config")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      common::joinPaths(serverPath,
      "bob", "models", "bm1", "1", "model.config")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      common::joinPaths(serverPath,
      "bob", "models", "bm2", "2", "model.config")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      common::joinPaths(serverPath,
      "trudy", "models", "tm1", "3", "model.config")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      common::joinPaths(serverPath,
      "trudy", "models", "tm2", "2", "model.config")));

  ServerConfig srv;
  srv.SetUrl(common::URI("http://localhost:8001/"));
  _conf.AddServer(srv);
}

/// \brief Creates a directory structure in the build directory with 3 models
void createLocal3Models(ClientConfig &_conf)
{
  igndbg << "Creating 3 local models in [" << common::cwd() << "]" << std::endl;

  auto serverPath = common::joinPaths("test_cache", "localhost:8007");
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "alice", "models", "am1", "2")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "bob", "models", "bm1", "1")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "trudy", "models", "tm1", "3")));

  std::ofstream fout(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      std::ofstream::trunc);
  fout << "<?xml version=\"1.0\"?>";
  fout.flush();
  fout.close();

  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      common::joinPaths(serverPath,
      "bob", "models", "bm1", "1", "model.config")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "models", "am1", "2", "model.config"),
      common::joinPaths(serverPath,
      "trudy", "models", "tm1", "3", "model.config")));

  ServerConfig srv;
  srv.SetUrl(common::URI("http://localhost:8007/"));
  _conf.AddServer(srv);
}

/// \brief Creates a directory structure in the build directory with 6 worlds
void createLocal6Worlds(ClientConfig &_conf)
{
  igndbg << "Creating 6 local worlds in [" << common::cwd() << "]" << std::endl;

  auto serverPath = common::joinPaths("test_cache", "localhost:8001");
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "alice", "worlds", "am2", "1")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "bob", "worlds", "bm1", "1")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "bob", "worlds", "bm2", "2")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "trudy", "worlds", "tm1", "3")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "trudy", "worlds", "tm2", "2")));

  std::ofstream fout(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      std::ofstream::trunc);
  fout << "<?xml version=\"1.0\"?>";
  fout.flush();
  fout.close();

  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      common::joinPaths(serverPath,
      "alice", "worlds", "am2", "1", "world.world")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      common::joinPaths(serverPath,
      "bob", "worlds", "bm1", "1", "world.world")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      common::joinPaths(serverPath,
      "bob", "worlds", "bm2", "2", "world.world")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      common::joinPaths(serverPath,
      "trudy", "worlds", "tm1", "3", "world.world")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      common::joinPaths(serverPath,
      "trudy", "worlds", "tm2", "2", "world.world")));

  ServerConfig srv;
  srv.SetUrl(common::URI("http://localhost:8001/"));
  _conf.AddServer(srv);
}

/// \brief Creates a directory structure in the build directory with 3 worlds
void createLocal3Worlds(ClientConfig &_conf)
{
  igndbg << "Creating 3 local worlds in [" << common::cwd() << "]" << std::endl;

  auto serverPath = common::joinPaths("test_cache", "localhost:8007");
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "bob", "worlds", "bm1", "1")));
  ASSERT_TRUE(common::createDirectories(common::joinPaths(serverPath,
      "trudy", "worlds", "tm1", "3")));

  std::ofstream fout(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      std::ofstream::trunc);
  fout << "<?xml version=\"1.0\"?>";
  fout.flush();
  fout.close();

  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      common::joinPaths(serverPath,
      "bob", "worlds", "bm1", "1", "world.world")));
  ASSERT_TRUE(common::copyFile(common::joinPaths(serverPath,
      "alice", "worlds", "am1", "2", "world.world"),
      common::joinPaths(serverPath,
      "trudy", "worlds", "tm1", "3", "world.world")));

  ServerConfig srv;
  srv.SetUrl(common::URI("http://localhost:8007/"));
  _conf.AddServer(srv);
}

/////////////////////////////////////////////////
class LocalCacheTest : public ::testing::Test
{
  public: void SetUp() override
  {
    common::Console::SetVerbosity(4);
  }
};

/////////////////////////////////////////////////
/// \brief Iterate through all models in cache
// See https://github.com/gazebosim/gz-fuel-tools/issues/231
TEST_F(LocalCacheTest, IGN_UTILS_TEST_DISABLED_ON_WIN32(AllModels))
{
  ASSERT_EQ(0, ChangeDirectory(PROJECT_BINARY_PATH));
  common::removeAll("test_cache");
  ASSERT_TRUE(common::createDirectories("test_cache"));
  ClientConfig conf;
  conf.SetCacheLocation(common::joinPaths(common::cwd(), "test_cache"));
  createLocal6Models(conf);
  createLocal3Models(conf);

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  LocalCache cache(&conf);
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

  auto iter = cache.AllModels();
  std::set<std::string> uniqueNames;
  while (iter)
  {
    uniqueNames.insert(iter->Identification().UniqueName());
    ++iter;
  }
  EXPECT_EQ(9u, uniqueNames.size());

  EXPECT_NE(uniqueNames.end(), uniqueNames.find(
      "http://localhost:8001/alice/models/am1"));
}

/////////////////////////////////////////////////
/// \brief Get all models that match some fields
/// \brief Iterate through all models in cache
TEST_F(LocalCacheTest, MatchingModels)
{
  ASSERT_EQ(0, ChangeDirectory(PROJECT_BINARY_PATH));
  common::removeAll("test_cache");
  ASSERT_TRUE(common::createDirectories("test_cache"));
  ClientConfig conf;
  conf.Clear();
  conf.SetCacheLocation(common::joinPaths(common::cwd(), "test_cache"));
  createLocal6Models(conf);
  createLocal3Models(conf);

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  LocalCache cache(&conf);
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

  ModelIdentifier am1;
  am1.SetServer(conf.Servers().front());
  am1.SetOwner("alice");
  am1.SetName("am1");
  auto iter = cache.MatchingModels(am1);

  std::set<std::string> uniqueNames;
  while (iter)
  {
    EXPECT_EQ("alice", iter->Identification().Owner());
    EXPECT_EQ("am1", iter->Identification().Name());

    uniqueNames.insert(iter->Identification().UniqueName());
    ++iter;
  }
  EXPECT_EQ(1u, uniqueNames.size());

  am1.SetServer(conf.Servers().back());
  auto iter2 = cache.MatchingModels(am1);
  while (iter2)
  {
    EXPECT_EQ("alice", iter2->Identification().Owner());
    EXPECT_EQ("am1", iter2->Identification().Name());

    uniqueNames.insert(iter2->Identification().UniqueName());
    ++iter2;
  }
  EXPECT_EQ(2u, uniqueNames.size());
}

/////////////////////////////////////////////////
/// \brief Get a specific model from cache
/// \brief Iterate through all models in cache
TEST_F(LocalCacheTest, MatchingModel)
{
  ASSERT_EQ(0, ChangeDirectory(PROJECT_BINARY_PATH));
  common::removeAll("test_cache");
  ASSERT_TRUE(common::createDirectories("test_cache"));
  ClientConfig conf;
  conf.SetCacheLocation(common::joinPaths(common::cwd(), "test_cache"));
  createLocal6Models(conf);

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  LocalCache cache(&conf);
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

  ServerConfig srv1;
  srv1.SetUrl(common::URI("http://localhost:8001/"));

  ServerConfig srv2;
  srv2.SetUrl(common::URI("http://localhost:8002/"));

  ModelIdentifier am1;
  am1.SetServer(srv1);
  am1.SetOwner("alice");
  am1.SetName("am1");
  auto am1Model = cache.MatchingModel(am1);
  ASSERT_TRUE(am1Model);
  EXPECT_EQ("alice", am1Model.Identification().Owner());
  EXPECT_EQ("am1", am1Model.Identification().Name());
  EXPECT_EQ("http://localhost:8001/",
      am1Model.Identification().Server().Url().Str());

  ModelIdentifier tm2;
  tm2.SetServer(srv1);
  tm2.SetOwner("trudy");
  tm2.SetName("tm2");
  EXPECT_TRUE(cache.MatchingModel(tm2));

  ModelIdentifier bogus1;
  bogus1.SetServer(srv2);
  bogus1.SetOwner("trudy");
  bogus1.SetName("tm2");
  EXPECT_FALSE(cache.MatchingModel(bogus1));

  ModelIdentifier bogus2;
  bogus2.SetServer(srv1);
  bogus2.SetOwner("tfudy");
  bogus2.SetName("tm2");
  EXPECT_FALSE(cache.MatchingModel(bogus2));

  ModelIdentifier bogus3;
  bogus3.SetServer(srv1);
  bogus3.SetOwner("trudy");
  bogus3.SetName("tm3");
  EXPECT_FALSE(cache.MatchingModel(bogus3));
}

/////////////////////////////////////////////////
/// \brief Iterate through all worlds in cache
/// \brief Iterate through all models in cache
TEST_F(LocalCacheTest, AllWorlds)
{
  ASSERT_EQ(0, ChangeDirectory(PROJECT_BINARY_PATH));
  common::removeAll("test_cache");
  ASSERT_TRUE(common::createDirectories("test_cache"));
  ClientConfig conf;
  conf.SetCacheLocation(common::joinPaths(common::cwd(), "test_cache"));
  createLocal6Worlds(conf);
  createLocal3Worlds(conf);

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  LocalCache cache(&conf);
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif


  auto iter = cache.AllWorlds();
  std::set<std::string> uniqueNames;
  while (iter)
  {
    uniqueNames.insert(iter->UniqueName());
    ++iter;
  }
  EXPECT_EQ(9u, uniqueNames.size());
#ifdef _WIN32
  EXPECT_NE(uniqueNames.end(), uniqueNames.find(
    common::joinPaths("localhost8001", "alice", "worlds", "am1")));
#else
  EXPECT_NE(uniqueNames.end(), uniqueNames.find(
    common::joinPaths("localhost:8001", "alice", "worlds", "am1")));
#endif
}

/////////////////////////////////////////////////
/// \brief Get all worlds that match some fields
/// \brief Iterate through all models in cache
TEST_F(LocalCacheTest, MatchingWorlds)
{
  ASSERT_EQ(0, ChangeDirectory(PROJECT_BINARY_PATH));
  common::removeAll("test_cache");
  ASSERT_TRUE(common::createDirectories("test_cache"));
  ClientConfig conf;
  conf.Clear();
  conf.SetCacheLocation(common::joinPaths(common::cwd(), "test_cache"));
  createLocal6Worlds(conf);
  createLocal3Worlds(conf);

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  LocalCache cache(&conf);
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif


  WorldIdentifier am1;
  am1.SetServer(conf.Servers().front());
  am1.SetOwner("alice");
  am1.SetName("am1");
  auto iter = cache.MatchingWorlds(am1);

  std::set<std::string> uniqueNames;
  while (iter)
  {
    EXPECT_EQ("alice", iter->Owner());
    EXPECT_EQ("am1", iter->Name());

    uniqueNames.insert(iter->UniqueName());
    ++iter;
  }
  EXPECT_EQ(1u, uniqueNames.size());
}

/////////////////////////////////////////////////
/// \brief Get a specific world from cache
/// \brief Iterate through all models in cache
TEST_F(LocalCacheTest, MatchingWorld)
{
  ASSERT_EQ(0, ChangeDirectory(PROJECT_BINARY_PATH));
  common::removeAll("test_cache");
  ASSERT_TRUE(common::createDirectories("test_cache"));
  ClientConfig conf;
  conf.SetCacheLocation(common::joinPaths(common::cwd(), "test_cache"));
  createLocal6Worlds(conf);

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  LocalCache cache(&conf);
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

  ServerConfig srv1;
  srv1.SetUrl(common::URI("http://localhost:8001/"));

  ServerConfig srv2;
  srv2.SetUrl(common::URI("http://localhost:8002/"));

  WorldIdentifier am1;
  am1.SetServer(srv1);
  am1.SetOwner("alice");
  am1.SetName("am1");
  EXPECT_TRUE(cache.MatchingWorld(am1));
  EXPECT_EQ("alice", am1.Owner());
  EXPECT_EQ("am1", am1.Name());
  EXPECT_EQ("http://localhost:8001/", am1.Server().Url().Str());

  WorldIdentifier tm2;
  tm2.SetServer(srv1);
  tm2.SetOwner("trudy");
  tm2.SetName("tm2");
  EXPECT_TRUE(cache.MatchingWorld(tm2));

  WorldIdentifier bogus1;
  bogus1.SetServer(srv2);
  bogus1.SetOwner("trudy");
  bogus1.SetName("tm2");
  EXPECT_FALSE(cache.MatchingWorld(bogus1));

  WorldIdentifier bogus2;
  bogus2.SetServer(srv1);
  bogus2.SetOwner("tfudy");
  bogus2.SetName("tm2");
  EXPECT_FALSE(cache.MatchingWorld(bogus2));

  WorldIdentifier bogus3;
  bogus3.SetServer(srv1);
  bogus3.SetOwner("trudy");
  bogus3.SetName("tm3");
  EXPECT_FALSE(cache.MatchingWorld(bogus3));
}

/////////////////////////////////////////////////
/// \brief Create the bytes of a zip archive whose first entries are valid
/// but whose last entry fails libzip's CRC check, so that Zip::Extract
/// writes some files to disk before failing.
/// \param[in] _workDir Scratch directory to build the archive in.
/// \return The archive contents, or an empty string on failure.
std::string partiallyCorruptZipData(const std::string &_workDir)
{
  auto srcDir = common::joinPaths(_workDir, "corrupt_src");
  auto zipPath = common::joinPaths(_workDir, "corrupt.zip");
  // The work dir is shared between tests; start from a clean slate.
  common::removeAll(srcDir);
  common::removeFile(zipPath);
  if (!common::createDirectories(srcDir))
    return "";
  for (const std::string name : {"model.config", "a.txt", "b.txt"})
  {
    std::ofstream f(common::joinPaths(srcDir, name));
    f << "content of " << name;
  }

  if (!Zip::Compress(srcDir, zipPath))
    return "";

  std::ifstream in(zipPath, std::ios::binary);
  std::string raw((std::istreambuf_iterator<char>(in)),
                  std::istreambuf_iterator<char>());

  // Flip the CRC-32 (offset 16) of the last central directory entry.
  auto pos = raw.rfind(std::string("PK\x01\x02", 4));
  if (pos == std::string::npos || pos + 16 >= raw.size())
    return "";
  raw[pos + 16] = static_cast<char>(raw[pos + 16] ^ 0xFF);
  return raw;
}

/////////////////////////////////////////////////
/// \brief A model whose archive fails to extract must not leave a partially
/// extracted directory in the cache.
TEST_F(LocalCacheTest, SaveModelRemovesPartialExtraction)
{
  ClientConfig conf;
  conf.SetCacheLocation(common::joinPaths(common::cwd(), "test_cache"));
#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  LocalCache cache(&conf);
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

  auto data = partiallyCorruptZipData(common::cwd());
  ASSERT_FALSE(data.empty());

  ServerConfig srv;
  srv.SetUrl(common::URI("http://localhost:8007/", true));
  ModelIdentifier id;
  id.SetServer(srv);
  id.SetOwner("alice");
  id.SetName("corrupt_model");
  id.SetVersion(1);

  // Same layout as LocalCache::SaveModel. ModelIdentifier::UniqueName()
  // can't be used here: it keeps the URL scheme.
  auto versionedDir = common::joinPaths(conf.CacheLocation(),
      uriToPath(srv.Url()), id.Owner(), "models", id.Name(),
      id.VersionStr());

  EXPECT_FALSE(cache.SaveModel(id, data, false));
  EXPECT_FALSE(common::exists(versionedDir));

  // A failed overwrite must not leave partial content behind either.
  ASSERT_TRUE(common::createDirectories(versionedDir));
  EXPECT_FALSE(cache.SaveModel(id, data, true));
  EXPECT_FALSE(common::exists(versionedDir));

  EXPECT_FALSE(cache.MatchingModel(id));
}

/////////////////////////////////////////////////
/// \brief A world whose archive fails to extract must not leave a partially
/// extracted directory in the cache.
TEST_F(LocalCacheTest, SaveWorldRemovesPartialExtraction)
{
  ClientConfig conf;
  conf.SetCacheLocation(common::joinPaths(common::cwd(), "test_cache"));
#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  LocalCache cache(&conf);
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

  auto data = partiallyCorruptZipData(common::cwd());
  ASSERT_FALSE(data.empty());

  ServerConfig srv;
  srv.SetUrl(common::URI("http://localhost:8007/", true));
  WorldIdentifier id;
  id.SetServer(srv);
  id.SetOwner("alice");
  id.SetName("corrupt_world");
  id.SetVersion(1);

  auto versionedDir = common::joinPaths(conf.CacheLocation(),
      id.UniqueName(), id.VersionStr());

  EXPECT_FALSE(cache.SaveWorld(id, data, false));
  EXPECT_FALSE(common::exists(versionedDir));

  EXPECT_FALSE(cache.MatchingWorld(id));
}

//////////////////////////////////////////////////
int main(int argc, char **argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
