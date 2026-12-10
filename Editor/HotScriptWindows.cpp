#include "ScriptHotReload.hpp"
#ifdef _WIN32
bool Editor::HotScript::Load()
{
  return false;
}

bool Editor::HotScript::Reload()
{
  return false;
}

bool Editor::HotScript::Unload()
{
  return false;
}
#endif
