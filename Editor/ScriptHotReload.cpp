#include "ScriptHotReload.hpp"

#include "Engine.hpp"
#include "Components/ComponentUserScene.hpp"
#include "Util/LoggerUtil.hpp"
#include "External/ThomasMonkman_filewatch/FileWatch.hpp"

#define INST_GUARD(ret) \
  if (instance == nullptr){\
SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Tried to call {} when instance is nullptr", __FUNCTION__);\
return ret;}
std::shared_ptr<Editor::ScriptHotReload> Editor::ScriptHotReload::instance = nullptr;

bool Editor::ScriptHotReload::Init(std::filesystem::path folder)
{
  if (instance != nullptr)
    return false;
  instance = std::make_shared<ScriptHotReload>();
  filewatch::FileWatch<std::filesystem::path> watch(
    folder,
    [&](const std::filesystem::path& path, const filewatch::Event change_type)
    {
      SPDLOG_LOGGER_DEBUG(ENGINE_UTIL_LOGGER, "Path {} changed: {}", path.generic_string(),
                          Util::enum_to_string(change_type));
      instance->changed = true;

      switch (change_type)
      {
      case filewatch::Event::added:
        instance->New.push_back(path);
        break;
      case filewatch::Event::removed:
        instance->Deleted.push_back(path);
        break;
      case filewatch::Event::modified:
        instance->Changed.push_back(path);
        break;
      case filewatch::Event::renamed_old:
        instance->Renamed_Old.push_back(path);
        break;
      case filewatch::Event::renamed_new:
        instance->Renamed_New.push_back(path);
        break;
      };
    }
  );
  for (const auto& entry : std::filesystem::recursive_directory_iterator(folder))
  {
    if (entry.is_directory())
      continue;
    instance->New.push_back(entry.path());
    instance->changed = true;
  }
  return true;
}

void Editor::ScriptHotReload::Reload()
{
  if (!instance->changed)
    return;
  // Reload scene
  bool hasScene = true;
  auto so = Engine::Engine::instance->current_scene->FindObject("User scene");
  std::shared_ptr<ComponentUserScene> component;
  if (!so || !so->instance)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Failed to load user scene object");
    hasScene = false;
  }
  else
  {
    component = so->instance->GetComponent<ComponentUserScene>();
    if (!component)
    {
      SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Failed to load user component");
      hasScene = false;
    }
    else
    {
      if (component->isLoaded)
      {
        SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Cannot reload files while scene is playing");
        return;
      }
    }
  }
  if (hasScene)
  {
    component->Unload();
  }
  auto n = instance->Changed;
  for (std::filesystem::path& path : n)
  {
    auto scr = std::make_shared<HotScript>();
    scr->path = path;
    if (!scr->Load())
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load script from .so/.dll at {}", path.generic_string());
      continue;
    }
    instance->scripts.emplace(path, scr);
    instance->New.erase(std::find(instance->New.begin(), instance->New.end(), path));
  }
  auto ch = instance->Changed;
  for (std::filesystem::path& path : ch)
  {
    auto scr = instance->scripts.at(path);
    if (!scr->Reload())
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load script from .so/.dll at {}", path.generic_string());
      continue;
    }
    instance->Changed.erase(std::find(instance->Changed.begin(), instance->Changed.end(), path));
  }

  auto ro = instance->Renamed_Old;
  for (std::filesystem::path& path : ro)
  {
    auto scr = instance->scripts.at(path);
    if (!scr)
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to rename script from .so/.dll at {}", path.generic_string());
      continue;
    }
    auto new_path = instance->Renamed_New[0];
    instance->Renamed_Old.erase(std::ranges::find(instance->Renamed_Old, path));
    instance->Renamed_New.erase(std::ranges::find(instance->Renamed_Old, new_path));
    instance->scripts.erase(path);
    instance->scripts.emplace(new_path, scr);
  }

  auto d = instance->Deleted;
  for (std::filesystem::path& path : d)
  {
    auto scr = instance->scripts.at(path);
    if (!scr->Unload())
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load script from .so/.dll at {}", path.generic_string());
      continue;
    }
    instance->Deleted.erase(std::find(instance->Deleted.begin(), instance->Deleted.end(), path));
    instance->scripts.erase(path);
  }
  if (hasScene)
    component->Load();
}

void Editor::ScriptHotReload::Terminate()
{
  INST_GUARD();
  if (Engine::Engine::instance->current_scene->loadFailed())
  {
  }
  for (auto& [path, script] : instance->scripts)
  {
    script->Unload();
  }
  instance = nullptr;
}
