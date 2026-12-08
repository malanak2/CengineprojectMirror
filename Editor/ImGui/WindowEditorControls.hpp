#pragma once

#include <algorithm>
#include <functional>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>
#include <string>

#include "Components/ComponentUserScene.hpp"
#include "Editor.hpp"
#include "Engine.hpp"
#include "ImGui/Window.hpp"

namespace Editor
{
  class WindowEditorControls : public Window
  {
  public:
    std::string GetName() override { return "Editor controls"; }

  protected:
    void draw() override
    {
      auto ed = Editor::instance;
      if (!ed) return;

      std::function<void()> action;

      ImGui::Begin("Editor controls");

      ImGui::SeparatorText("User scene");
      auto user = ed->user_scene.lock();
      if (!user)
      {
        ImGui::TextDisabled("No user scene component");
      }
      else
      {
        const char* state = user->isPlaying
                              ? (user->isPaused ? "Paused" : "Playing")
                              : (user->isLoaded ? "Loaded (editing)" : "Not loaded");
        ImGui::Text("State: %s", state);

        auto button = [&](const char* label, bool enabled, void (ComponentUserScene::*fn)())
        {
          ImGui::BeginDisabled(!enabled);
          if (ImGui::Button(label))
            action = [user, fn] { ((*user).*fn)(); };
          ImGui::EndDisabled();
          ImGui::SameLine();
        };
        button("Play", user->isLoaded && !user->isPlaying, &ComponentUserScene::Play);
        button("Pause", user->CanPause(), &ComponentUserScene::Pause);
        button("Unpause", user->CanUnpause(), &ComponentUserScene::Unpause);
        button("Stop", user->isPlaying, &ComponentUserScene::Stop);
        ImGui::NewLine();
        button("Load", user->CanLoad(), &ComponentUserScene::Load);
        button("Unload", user->CanUnload(), &ComponentUserScene::Unload);
        button("Save", user->CanSave(), &ComponentUserScene::Save);
        ImGui::NewLine();
      }

      ImGui::SeparatorText("Editor camera");
      auto cam = ed->editor_camera.lock();
      auto obj = cam ? cam->object.lock() : nullptr;
      if (!obj)
      {
        ImGui::TextDisabled("No editor camera");
      }
      else
      {
        glm::vec3 pos = obj->GetPosition();
        if (ImGui::DragFloat3("Position", &pos.x, 0.05f))
          obj->SetWorldPosition(pos);

        if (!eulerActive)
          euler = glm::degrees(glm::eulerAngles(obj->GetRotation()));
        if (ImGui::DragFloat3("Rotation (deg)", &euler.x, 0.5f))
          obj->SetRotation(glm::normalize(glm::quat(glm::radians(euler))));
        eulerActive = ImGui::IsAnyItemActive();

        if (ImGui::Button("Reset pose"))
        {
          obj->SetPosition({0.0f, 3.0f, 10.0f});
          obj->SetRotation(glm::angleAxis(glm::radians(-16.7f), glm::vec3(1.0f, 0.0f, 0.0f)));
        }
        ImGui::TextDisabled("While mouse-look is on (Esc toggles), look overrides rotation.");
      }

      ImGui::SeparatorText("Scene cameras");
      auto scene = Engine::Engine::instance ? Engine::Engine::instance->current_scene : nullptr;
      if (scene)
      {
        ImGui::Text("%zu camera(s)", scene->cameras.size());
        for (size_t i = 0; i < scene->cameras.size(); ++i)
        {
          const auto& c = scene->cameras[i];
          auto o = c ? c->object.lock() : nullptr;
          auto so = o ? o->sceneobject.lock() : nullptr;
          std::string label = so ? so->_name : "(object missing)";
          ImGui::PushID(static_cast<int>(i));
          if (ImGui::RadioButton(label.c_str(), scene->camera == c))
            scene->camera = c;
          if (c && c == cam)
          {
            ImGui::SameLine();
            ImGui::TextDisabled("(editor camera)");
          }
          ImGui::PopID();
        }
        if (cam && std::find(scene->cameras.begin(), scene->cameras.end(), cam) == scene->cameras.end())
        {
          ImGui::TextColored(ImVec4(1, 0.6f, 0.2f, 1), "Editor camera is not in the scene's camera list");
          if (ImGui::Button("Add and activate"))
          {
            scene->cameras.push_back(cam);
            scene->camera = cam;
          }
        }
      }
      ImGui::End();
      if (action) action();
    }

  private:
    glm::vec3 euler = glm::vec3(0.0f);
    bool eulerActive = false;
  };
} // namespace Editor
