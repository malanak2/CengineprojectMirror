#include "HotScript.hpp"

#ifdef _WIN32



#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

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
    if (handle) FreeLibrary(static_cast<HMODULE>(handle));
    handle = nullptr;
    Register = Unregister = nullptr;
    std::filesystem::remove(loadedCopy, ec);
    return false;
  };

  handle = LoadLibraryW(loadedCopy.c_str());
  if (!handle)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "LoadLibrary failed for {} (error {})", path.generic_string(),
                        GetLastError());
    return fail();
  }
  auto h = static_cast<HMODULE>(handle);
  Register = reinterpret_cast<Engine::Main::RegisterPluginFn>(GetProcAddress(h, "Register"));
  Unregister = reinterpret_cast<Engine::Main::RegisterPluginFn>(GetProcAddress(h, "Unregister"));
  if (!Register || !Unregister)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "{} does not export Register/Unregister", path.generic_string());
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
  if (handle) FreeLibrary(static_cast<HMODULE>(handle));
  handle = nullptr;
  Register = Unregister = nullptr;
  std::error_code ec;
  std::filesystem::remove(loadedCopy, ec); // only possible after FreeLibrary
  loaded = false;
  return true;
}
#endif