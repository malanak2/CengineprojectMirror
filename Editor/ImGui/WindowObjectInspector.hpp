#pragma once

#include "ImGui/Window.hpp"
#include "ImGui/WindowScene.hpp"
#include "ImGuiRenderers.hpp"
#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>
#include <tracy/Tracy.hpp>
#include <utility>
#include "ScriptSystem.hpp"

namespace Editor
{
  class WindowObjectInspector : public Window
  {
  public:
    WindowObjectInspector(std::shared_ptr<WindowScene> sceneWindow)
    {
      this->sceneWindow = std::move(sceneWindow);
    }

    std::string GetName() override { return "Object Inspector"; }

  protected:
    std::shared_ptr<WindowScene> sceneWindow;
    // https://en.cppreference.com/cpp/string/byte/tolower
    static std::string str_tolower(std::string s)
    {
      std::transform(s.begin(), s.end(), s.begin(),
                     [](unsigned char c) { return std::tolower(c); });
      return s;
    }

    void draw() override
    {
      ZoneScoped;
      auto sceneObject = sceneWindow->sceneObject;
      ImGui::Begin(GetName().c_str());
      if (sceneObject == nullptr)
      {
        ImGui::Text("Please select an object");
        ImGui::End();
        return;
      }
      char buf[64] = {0};
      strncpy(buf, sceneObject->_name.c_str(), 63);

      if (ImGui::InputText("Name:", buf, 64))
      {
        sceneObject->_name = buf;
      }
      auto preso =
        std::dynamic_pointer_cast<Engine::PrefabSceneObject>(sceneObject);
      if (preso != nullptr)
      {
        char buf[128] = {0};
        strncpy(buf, preso->prefab_path.c_str(), 127);
        if (ImGui::InputText("Path", buf, 128))
        {
          preso->prefab_path = buf;
        }
      }
      auto nestedScene = std::dynamic_pointer_cast<Engine::Scene>(sceneObject);
      if (nestedScene != nullptr)
      {
        char buf[256] = {0};
        strncpy(buf, nestedScene->path.c_str(), 255);
        if (ImGui::InputText("Scene file", buf, 256))
        {
          nestedScene->path = buf;
        }
        if (nestedScene->loadFailed)
        {
          ImGui::TextUnformatted("Failed to load - reference is kept as-is");
        }
        if (ImGui::Button("Save scene file"))
        {
          nestedScene->Save();
        }
      }
      if (ImGui::CollapsingHeader("Values"))
      {
        auto obj = sceneObject->instance;
        if (obj)
        {
          if (obj->sceneobject.lock()->IsEnabled())
          {
            if (ImGui::Button("Disable"))
            {
              obj->sceneobject.lock()->SetIsEnabled(false);
            }
          }
          else
          {
            if (ImGui::Button("Enable"))
            {
              obj->sceneobject.lock()->SetIsEnabled(true);
            }
          }
          glm::vec3 localPos = obj->GetLocalPosition();
          if (ImGui::InputFloat3("XYZ", &localPos[0]))
          {
            obj->SetPosition(localPos);
          }
          ImGui::InputFloat3("Scale", &obj->scale[0]);
          static glm::vec3 angles = glm::vec3(0.0f);
          static Engine::Object* lastObject = nullptr;

          glm::quat local = obj->GetLocalRotation();
          glm::quat fromAngles = glm::quat(glm::radians(angles));
          // q and -q are the same rotation, so compare |dot|
          bool sameRotation = std::abs(glm::dot(local, fromAngles)) > 0.999999f;

          if (lastObject != obj.get() || !sameRotation)
          {
            angles = glm::degrees(glm::eulerAngles(local));
            lastObject = obj.get();
          }

          if (ImGui::DragFloat3("Rotation", &angles[0], 1.0f))
          {
            obj->SetRotation(glm::normalize(glm::quat(glm::radians(angles))));
          }
          if (ImGui::Checkbox("Inherit parent rotation",
                              &obj->inheritParentRotation))
          {
            obj->UpdateWorldTransform();
          }
        }
        ImGui::Checkbox("Follows paused execution", &obj->followsPausedExecution);
        ImGui::BeginDisabled();
        ImGui::Checkbox("Is Saveable", &obj->sceneobject.lock()->saveable);
        ImGui::EndDisabled();
      }
      std::vector<std::string> names = std::vector<std::string>();
      std::string todel;
      for (auto& [type, comp] : sceneObject->instance->_components)
      {
        if (comp != nullptr)
        {
          bool isCOpen;
          std::string title = "";
          if (!comp->IsValid())
          {
            title += "ERROR!!! ";
          }
          title += Engine::Main::ScriptSystem::instance->GetScript(comp->GetName())->displayname;
          title += "###";

          title += Engine::Main::ScriptSystem::instance->GetScript(comp->GetName())->name;
          if (ImGui::CollapsingHeader(title.c_str()))
          {
            ImGuiR::ImGuiComponentRenderer::instance->Render(comp);
            ImGui::Separator();
            if (ImGui::Button(
              ("Remove##" + (std::string)comp->GetName().data()).c_str()))
            {
              todel = comp->GetName().data();
            }
          }
        }
        ImGui::Separator();
        ImGui::Separator();
        names.insert(names.end(), std::string(comp->GetName()));
      }
      if (todel != "")
      {
        sceneObject->instance->RemoveComponent(todel);
      }
      ImGui::Text("Add components");
      static char search[256] = "";
      ImGui::InputText("Title", search, sizeof(search));
      for (const auto& info :
           Engine::Main::ScriptSystem::instance->All())
      {
        if (info->hideInEditor)
        {
          continue;
        }
        auto name = std::string(info->displayname.data());
        auto it = find(names.begin(), names.end(), name);

        if (it != names.end())
        {
          continue;
        }

        if (search[0] != '\0')
        {
          if (str_tolower(name).find(str_tolower(search)) == std::string::npos)
          {
            continue;
          }
        }
        if (ImGui::Button(name.c_str()))
        {
          TracyMessage(("Added component " + name).c_str(),
                       ("Added component " + name).size());
          sceneObject->instance->AddComponent(name);
        }
      }
      ImGui::End();
    }
  };
} // namespace Editor
