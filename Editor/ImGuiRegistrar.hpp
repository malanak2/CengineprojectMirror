#pragma once
#include "ImGui/Window.hpp"
#include "ImGui/WindowChangeKeybind.hpp"
#include "ImGui/WindowGraphicsDebug.hpp"
#include "ImGui/WindowInputMaps.hpp"
#include "ImGui/WindowObjectInspector.hpp"
#include "ImGui/WindowPhysicsSystemDebug.hpp"
#include "ImGui/WindowScene.hpp"
#include "ImGui/WindowToggles.hpp"
#include "ImGuiRenderers.hpp"
#include "InputSystem.hpp"
#include <imgui.h>
#include <implot.h>
#include <memory>
#include <tracy/Tracy.hpp>
#ifdef DEBUG
#include "ImGui/WindowReflectionOverview.hpp"
#endif
namespace Editor
{
  namespace ImGuiR
  {
    class ImGuiRegistrar
    {
    public:
      std::vector<std::shared_ptr<Window>> windows = {};
      std::shared_ptr<WindowToggles> wtgles;

    public:
      void Register();
    };
  } // namespace ImGuiR
} // namespace Editor
