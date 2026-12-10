#pragma once
#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>

#include "ScriptSystem.hpp"

namespace Editor
{
  class HotScript
  {
  public:
    Engine::Main::RegisterPluginFn Register = nullptr;
    Engine::Main::RegisterPluginFn Unregister = nullptr;
    std::filesystem::path path;
    std::filesystem::path loadedCopy;
    std::filesystem::file_time_type stamp{};
    void* handle = nullptr;
    bool loaded = false;

    bool Load();
    bool Unload();
    ~HotScript() { Unload(); }

    static std::filesystem::path MakeCopy(const std::filesystem::path& src)
    {
      static std::atomic<unsigned long long> counter{0};
      namespace fs = std::filesystem;
      std::error_code ec;
      fs::path dir = fs::temp_directory_path(ec) / "cengine_hot";
      fs::create_directories(dir, ec);
      auto tick = std::chrono::system_clock::now().time_since_epoch().count();
      fs::path dst = dir / (src.stem().string() + "." + std::to_string(tick) + "." +
        std::to_string(counter++) + src.extension().string());
      fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
      return ec ? fs::path{} : dst;
    }
  };
}
