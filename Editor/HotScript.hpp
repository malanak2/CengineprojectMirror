#pragma once
#include "ScriptSystem.hpp"

namespace Editor
{
  class HotScript
  {
  public:
    void (*Register)(Engine::Main::ScriptSystem*) = nullptr;
    void (*Unregister)(Engine::Main::ScriptSystem*) = nullptr;
    std::filesystem::path path = "";
    bool loaded = false;
    bool Load();
    bool Reload();
    bool Unload();
  };
}
