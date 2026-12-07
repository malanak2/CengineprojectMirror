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
      void Register()
      {
        windows.insert(windows.end(), std::make_shared<WindowScene>());
        windows.insert(windows.end(),
                       std::make_shared<WindowObjectInspector>(
                         std::static_pointer_cast<WindowScene>(windows[0])));
        windows.insert(windows.end(), std::make_shared<WindowInputMaps>());
        auto a = std::make_shared<WindowChangeKeybind>();
        windows.insert(windows.end(), a);
        a->isOpen = false;
        windows.insert(windows.end(),
                       std::make_shared<WindowPhysicsSystemDebug>(std::static_pointer_cast<WindowScene>(windows[0])));
        windows.insert(windows.end(), std::make_shared<WindowGraphicsDebug>());
#ifdef DEBUG
        windows.insert(windows.end(),
                       std::make_shared<WindowReflectionDebug>(
                         std::static_pointer_cast<WindowScene>(windows[0])));
#endif
        wtgles = std::make_shared<WindowToggles>();
        wtgles->windows = &windows;
        Engine::Graphics::Main::instance->init->insert(
          Engine::Graphics::Main::instance->init->end(), []()
          {
            SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "IMGUI initializing");
            IMGUI_CHECKVERSION();
            ImGui::CreateContext();
            ImPlot::CreateContext();
            ImGuiIO& io = ImGui::GetIO();
            (void)io;
            io.ConfigFlags |=
              ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls

            io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

            ImGui::StyleColorsDark();

            ImGuiStyle& style = ImGui::GetStyle();
            style.ScaleAllSizes(IMGUI_SCALE);
            style.FontScaleDpi = IMGUI_SCALE;
            if (io.ConfigFlags)
            {
              // ImGuiConfigFlags_ViewportsEnable) {
              style.WindowRounding = 0.0f;
              style.Colors[ImGuiCol_WindowBg].w = 1.0f;
            }
            ImGui_ImplGlfw_InitForOpenGL(Engine::Graphics::Main::instance->window,
                                         true);
            ImGui_ImplOpenGL3_Init("#version 460");
          });
        Engine::Graphics::Main::instance->preRender->insert(
          Engine::Graphics::Main::instance->preRender->end(), [this]()
          {
            {
              ZoneScopedN("ImGui Setup");
              ImGui_ImplOpenGL3_NewFrame();
              ImGui_ImplGlfw_NewFrame();
              ImGui::NewFrame();

              ImGuiWindowFlags window_flags =
                ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_MenuBar;
            }
            //           ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(),
            //           ImGuiDockNodeFlags_PassthruCentralNode);
            {
              ZoneScopedN("ImGui build up frame");
              for (const auto& w : windows)
              {
                w->Draw();
              }
              wtgles->Draw();
#ifdef UNIT_TESTING
              static bool open = true;
              ImGuiTestEngine_ShowTestEngineWindows(Testing::engine, &open);
#endif
            }

#ifdef UNIT_TESTING
            ImGuiTestEngine_PreSwap(Testing::engine);
#endif
          });
        Engine::Graphics::Main::instance->postRender->insert(
          Engine::Graphics::Main::instance->postRender->end(), []()
          {
            ZoneScopedN("ImGui Render");
            if (Config::inst->graphics->enableAntiAliasing)
            {
              glDisable(GL_MULTISAMPLE);
            }
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            if (Config::inst->graphics->enableAntiAliasing)
            {
              glEnable(GL_MULTISAMPLE);
            }

#ifdef UNIT_TESTING
            ImGuiTestEngine_PostSwap(Testing::engine);
#endif
          });

        Engine::Graphics::Main::instance->terminate->insert(
          Engine::Graphics::Main::instance->terminate->end(), []()
          {
#ifdef UNIT_TESTING
            ImGuiTestEngine_Stop(Testing::engine);
#endif
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplGlfw_Shutdown();
            ImPlot::DestroyContext();
            ImGui::DestroyContext();

#ifdef UNIT_TESTING
            ImGuiTestEngine_DestroyContext(Testing::engine);
#endif
          });
        Engine::InputSystem::onCallback.insert(
          Engine::InputSystem::onCallback.end(),
          [](GLFWwindow* window, int key, int scancode, int action, int mods)
          {
            ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);
          });
        Engine::InputSystem::onMouseButton.push_back(
          [](GLFWwindow* window, int button, int action, int mods)
          {
            ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);
          });
        Engine::InputSystem::onCursorMove.push_back(
          [](GLFWwindow* window, double xpos, double ypos)
          {
            ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);
          });
        Engine::InputSystem::onMouseScroll.push_back(
          [](GLFWwindow* window, double xoffset, double yoffset)
          {
            ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
          });
      }
    };
  } // namespace ImGuiR
} // namespace Editor
