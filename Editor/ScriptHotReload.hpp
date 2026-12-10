#pragma once
#include <chrono>
#include <filesystem>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <string>

#include "HotScript.hpp"

namespace Editor
{
  class ComponentUserScene;

  class ScriptHotReload
  {
  public:
    using BuildFn = std::function<bool(std::string* output)>;

    //! @param sourceDir  project/src
    //! @param moduleDir  project/build/hotreload
    //! @param build      Builds the `scripts` target (runs on a worker thread)
    static bool Init(std::filesystem::path sourceDir, std::filesystem::path moduleDir, BuildFn build);
    //! Loads modules that already exist in moduleDir (call before the user scene is loaded)
    static void LoadExisting(ComponentUserScene& scene);
    static void Tick(ComponentUserScene& scene);
    static void Terminate();
    static bool IsBuilding();

    static std::shared_ptr<ScriptHotReload> instance;

  private:
    struct FileStamp
    {
      std::filesystem::file_time_type time;
      std::uintmax_t size = 0;
      bool operator==(const FileStamp&) const = default;
    };
    using Snapshot = std::map<std::filesystem::path, FileStamp>;

    struct BuildResult
    {
      bool ok = false;
      std::string output;
    };

    Snapshot ScanSources() const;
    void StartBuild();
    //! @return false if it has to be retried later (e.g. scene is playing)
    bool ApplyModules(ComponentUserScene& scene);

    std::filesystem::path sourceDir;
    std::filesystem::path moduleDir;
    BuildFn builder;

    Snapshot known;
    std::chrono::steady_clock::time_point lastPoll{};
    std::chrono::steady_clock::time_point lastChange{};
    bool sourcesDirty = false;

    bool building = false;
    std::future<BuildResult> buildFuture;
    bool applyPending = false;

    std::map<std::filesystem::path, std::unique_ptr<HotScript>> modules;

  public:
    ScriptHotReload() = default;
  };
}