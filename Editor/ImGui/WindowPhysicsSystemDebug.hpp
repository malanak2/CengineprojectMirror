#pragma once

#include "Engine.hpp"
#include "ImGui/Window.hpp"
#include "Physics/PhysicsSystem.hpp"
#include <imgui.h>

namespace Editor
{
  class WindowPhysicsSystemDebug : public Window
  {
  public:
    std::string GetName() override { return "WindowPhysicsSystemDebug"; }

    WindowPhysicsSystemDebug(std::shared_ptr<WindowScene> windowScene)
    {
      this->windowScene = windowScene;
    }

  protected:
    void draw() override
    {
      ImGui::Begin(GetName().c_str());

      const float current =
        Engine::Engine::isSimulationEnabled
          ? Engine::Physics::PhysicsSystem::currentTicksPerSecond
          : 0.0f;
      ImGui::Text("Bounding Boxes: %zu",
                  Engine::Physics::PhysicsSystem::boundingBoxes.size());
      ImGui::Text("PhysicObjects: %zu",
                  Engine::Physics::PhysicsSystem::cphysics.size());
      ImGui::InputFloat("DesiredTicksPerSecond:",
                        &Engine::Physics::PhysicsSystem::physics_framerate);
      ImGui::Text("CurrentTicksPerSecond: %.1f\n", current);
      ImGui::Checkbox("Interpolate rendering",
                      &Engine::Physics::PhysicsSystem::interpolateRendering);
      if (ImGui::CollapsingHeader("BBs"))
      {
        for (auto bb : Engine::Physics::PhysicsSystem::boundingBoxes)
        {
          auto so = bb->object.lock()->sceneobject.lock();
          ImGui::PushID(so.get());
          ImGui::Text("%s", so->_name.c_str());
          ImGui::SameLine();
          if (ImGui::Button("Select##PhysDebugBB"))
          {
            windowScene->sceneObject = so;
          }
          ImGui::PopID();
        }
      }

      if (ImGui::CollapsingHeader("PhysObjs"))
      {
        for (auto po : Engine::Physics::PhysicsSystem::cphysics)
        {
          auto so = po->object.lock()->sceneobject.lock();
          ImGui::PushID(so.get());
          ImGui::Text("%s", so->_name.c_str());
          ImGui::SameLine();
          if (ImGui::Button("Select##PhysDebugPH"))
          {
            windowScene->sceneObject = so;
          }
          ImGui::PopID();
        }
      }

      ImGui::End();
    }

  private:
    std::shared_ptr<WindowScene> windowScene;
  };
} // namespace Editor
