#pragma once
#include "ImGui/Window.hpp"
#include "ImGui/WindowChangeKeybind.hpp"
#include "ImGui/WindowGraphicsDebug.hpp"
#include "ImGui/WindowInputMaps.hpp"
#include "ImGui/WindowObjectInspector.hpp"
#include "ImGui/WindowPhysicsSystemDebug.hpp"
#include "ImGui/WindowScene.hpp"
#include "ImGui/WindowProject.hpp"
#include "ImGui/WindowToggles.hpp"
#include "ImGuiRenderers.hpp"
#include "InputSystem.hpp"
#include <imgui.h>
#include <implot.h>
#include <memory>
#include <tracy/Tracy.hpp>

#include "ImGui/WindowEditorControls.hpp"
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
      std::shared_ptr<WindowLauncher> launcher;
      std::shared_ptr<WindowProject> projectWindow;
      std::shared_ptr<WindowEditorControls> controlsWindow;

    public:
      void Register();
    };
  } // namespace ImGuiR
} // namespace Editor
