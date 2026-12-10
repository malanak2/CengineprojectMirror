#include <iostream>
#include <spdlog/logger.h>
#include <spdlog/spdlog.h>
#include <tracy/Tracy.hpp>

#include "Testing/Testing.hpp"

#include "Editor/ImGuiRegistrar.hpp"
#include "Editor/ImGuiRenderers.hpp"
#include "Engine/Engine.hpp"
#include "Editor/External/Taywee args/args.hpp"
#include <cstdio>
#include <cstring>

#include "Editor.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif
/*
// No need to make allocations synchronous without Tracy enabled
#ifdef TRACY_ENABLE
void *operator new(std ::size_t count) {
  auto ptr = malloc(count);
  TracyAlloc(ptr, count);
  return ptr;
}
void operator delete(void *ptr) noexcept {
  TracyFree(ptr);
  free(ptr);
}
#endif
*/
// By claude
namespace spdlog::sinks
{
  class sink;
}

namespace
{
#ifdef _WIN32
  bool g_attachedToParent = false;

  // Blank the shell prompt that was printed before we attached
  void ErasePromptLine()
  {
    HANDLE out = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
                             FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                             OPEN_EXISTING, 0, nullptr);
    if (out == INVALID_HANDLE_VALUE)
      return;
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(out, &info) && info.dwCursorPosition.X > 0)
    {
      COORD start{0, info.dwCursorPosition.Y};
      DWORD n;
      FillConsoleOutputCharacterW(out, L' ', info.dwCursorPosition.X, start, &n);
      SetConsoleCursorPosition(out, start);
    }
    CloseHandle(out);
  }

  // Press Enter on the shell's behalf so it prints a fresh prompt
  void RestorePrompt()
  {
    if (!g_attachedToParent)
      return;
    HANDLE in = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE,
                            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                            OPEN_EXISTING, 0, nullptr);
    if (in == INVALID_HANDLE_VALUE)
      return;
    INPUT_RECORD rec[2]{};
    for (int i = 0; i < 2; ++i)
    {
      auto& k = rec[i].Event.KeyEvent;
      rec[i].EventType = KEY_EVENT;
      k.bKeyDown = (i == 0);
      k.wRepeatCount = 1;
      k.wVirtualKeyCode = VK_RETURN;
      k.wVirtualScanCode = static_cast<WORD>(MapVirtualKeyW(VK_RETURN, MAPVK_VK_TO_VSC));
      k.uChar.UnicodeChar = L'\r';
    }
    DWORD n;
    WriteConsoleInputW(in, rec, 2, &n);
    CloseHandle(in);
  }

  bool g_ownsConsole = false;
#endif
  void LeaveConsole()
  {
#ifdef _WIN32
    if (!g_attachedToParent && !g_ownsConsole)
      return; // nothing of ours to leave (no console, or stdout was redirected)
    Engine::Engine::SetConsoleLogging(false); // stop writing before the handle dies
    std::fflush(stdout);
    std::fflush(stderr);
    RestorePrompt(); // no-op unless we attached to a parent terminal
    g_attachedToParent = false; // so the atexit hook doesn't press Enter twice
    g_ownsConsole = false;
    FreeConsole();
    std::freopen("NUL", "w", stdout);
    std::freopen("NUL", "w", stderr);
    std::freopen("NUL", "r", stdin);
#endif
  }

  bool EnsureConsole(bool requested)
  {
#ifdef _WIN32
    if (GetConsoleWindow())
      return true;

    // stdout already redirected (IDE pipe, `> file`): leave it alone
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out != nullptr && out != INVALID_HANDLE_VALUE)
      return true;
    bool ok = false;
    if (AttachConsole(ATTACH_PARENT_PROCESS))
    {
      ok = g_attachedToParent = true;
    }
    else if (requested && AllocConsole())
    {
      ok = g_ownsConsole = true;
    }

    if (ok)
    {
      std::freopen("CONOUT$", "w", stdout);
      std::freopen("CONOUT$", "w", stderr);
      std::freopen("CONIN$", "r", stdin);
      if (g_attachedToParent)
      {
        ErasePromptLine();
        std::atexit(RestorePrompt); // runs on return from main / std::exit
      }
    }
    return ok;
#else
    (void)requested;
    return true;
#endif
  }
} // namespace
// End by claude
namespace Editor
{
  void RegisterEditorScripts();
}

int main(int argc, char** argv)
{
  // Arguments setup
  args::ArgumentParser parser("This is the cengine project editor.");
  args::HelpFlag help(parser, "help", "Display this help menu", {'h', "help"});
  args::Flag useCon(parser, "console", "Log to console", {"console"});
  Engine::Engine::hasConsole = EnsureConsole(true);
  try
  {
    parser.ParseCLI(argc, argv);
  }
  catch (const args::Completion& e)
  {
    std::cout << e.what();
    return 0;
  }
  catch (const args::Help&)
  {
    std::cout << parser;
    return 0;
  }
  catch (const args::ParseError& e)
  {
    std::cerr << e.what() << std::endl;
    std::cerr << parser;
    return 1;
  }
  if (!useCon.Get())
  {
    LeaveConsole();
  }

  Editor::ImGuiR::ImGuiRegistrar rg;
  ZoneScopedNS("main", 64);
  {
    ZoneScopedN("Create script registry")
    Engine::Main::RegisterEngineScripts();
    Editor::RegisterEditorScripts();
  }
  /// Inject functions
  {
    ZoneScopedN("Register ImGui");
    rg.Register();
  }
  /// Init engine
  {
    ZoneScopedN("Initialize Engine");
    Engine::Engine::Init();
  }
  // Print found components
  {
    // No zonescoped - come on, if this takes more than few microseconds there is something REALLY wrong (or you have like 100k components ig)
#ifdef DEBUG
    for (const auto& script_info : Engine::Main::ScriptSystem::instance->All())
    {
      if (script_info == nullptr) continue;
      SPDLOG_LOGGER_DEBUG(ENGINE_UTIL_LOGGER, "Registered script: {}, display name: {}", std::string(script_info->name),
                          script_info->displayname);
    }
#endif
  }
  // Init editor ImGui
  {
    ZoneScopedN("Register imgui renderers");
    Editor::ImGuiR::ImGuiUniformRenderer::Init();
    Editor::ImGuiR::ImGuiComponentRenderer::Init();
  }
  {
    Editor::Testing::Setup();
  }
  /// Load scene
  {
    ZoneScopedN("Load scene");
    Editor::Editor::Init();
    auto empty = Engine::Scene::Create();
    empty->FinalizeCameras({});
    Engine::Engine::instance->current_scene = empty;
  }
  /// Run
  Engine::Engine::instance->Run();
  return 0;
}
