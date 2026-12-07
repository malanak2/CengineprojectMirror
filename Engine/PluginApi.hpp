#pragma once
#include "ScriptSystem.hpp"

#if defined(_WIN32)
#define PLUGIN_EXPORT extern "C" __declspec(dllexport)
#else
#define PLUGIN_EXPORT extern "C" __attribute__((visibility("default")))
#endif

using RegisterPluginFn = void(*)(Engine::Main::ScriptSystem* sys);
