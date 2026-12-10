#pragma once
#include <map>
#include <memory>

#include "HotScript.hpp"
#include "ScriptSystem.hpp"
#include "Util/EnumToString.hpp"

#ifdef COMPONENT_EXPORT_FUNCITONS
#undef COMPONENT_EXPORT_FUNCTIONS
#endif

#define COMPONENT_EXPORT_FUNCTIONS(ComponentName)                           \
    extern "C" void Register(Engine::Main::ScriptSystem* sys) { sys->RegisterScript<ComponentName>(); }\
    extern "C" void Unregister(Engine::Main::ScriptSystem* sys) { sys->UnregisterScript<ComponentName>(); }

namespace Editor
{
  class ScriptHotReload
  {
  public:
    static bool Init(std::filesystem::path folder);
    static void Reload();
    static void Terminate();
    static std::shared_ptr<ScriptHotReload> instance;

  private:
    std::filesystem::path folder;
    std::map<std::filesystem::path, std::shared_ptr<HotScript>> scripts;
    std::vector<std::filesystem::path> New = {};
    std::vector<std::filesystem::path> Changed = {};
    std::vector<std::filesystem::path> Renamed_Old = {};
    std::vector<std::filesystem::path> Renamed_New = {};
    std::vector<std::filesystem::path> Deleted = {};
    bool changed = false;
  };
}
