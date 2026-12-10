#include "HotScript.hpp"

#ifndef _WIN32
#include <dlfcn.h>

#include "Util/LoggerUtil.hpp"

bool Editor::HotScript::Load()
{
  if (loaded) return true;
  std::error_code ec;

  loadedCopy = MakeCopy(path);
  if (loadedCopy.empty())
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Could not copy module {}", path.generic_string());
    return false;
  }
  auto fail = [&]()
  {
    if (handle) dlclose(handle);
    handle = nullptr;
    Register = Unregister = nullptr;
    std::filesystem::remove(loadedCopy, ec);
    return false;
  };

  handle = dlopen(loadedCopy.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (!handle)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "dlopen failed for {}: {}", path.generic_string(), dlerror());
    return fail();
  }
  Register = reinterpret_cast<Engine::Main::RegisterPluginFn>(dlsym(handle, "Register"));
  Unregister = reinterpret_cast<Engine::Main::RegisterPluginFn>(dlsym(handle, "Unregister"));
  if (!Register || !Unregister)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER,
                        "{} does not export Register/Unregister (missing COMPONENT_EXPORT_FUNCTIONS?)",
                        path.generic_string());
    return fail();
  }
  stamp = std::filesystem::last_write_time(path, ec);
  Register(Engine::Main::ScriptSystem::instance.get());
  loaded = true;
  return true;
}

bool Editor::HotScript::Unload()
{
  if (!loaded && !handle) return true;
  if (Unregister) Unregister(Engine::Main::ScriptSystem::instance.get());
  if (handle) dlclose(handle);
  handle = nullptr;
  Register = Unregister = nullptr;
  std::error_code ec;
  std::filesystem::remove(loadedCopy, ec);
  loaded = false;
  return true;
}
#endif
