#include "ScriptHotReload.hpp"

#ifndef _WIN32

bool Editor::HotScript::Load()
{
  this->Register(Engine::Main::ScriptSystem::instance.get());
  return true;
}

bool Editor::HotScript::Reload()
{
  Unload();
  Load();
  return true;
}

bool Editor::HotScript::Unload()
{
  // TODO: Ensure all instances are removed from mem - Ideally unload scene beforehand
  this->Unregister(Engine::Main::ScriptSystem::instance.get());
  return true;
}
#endif
