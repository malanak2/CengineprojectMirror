#pragma once
#include <atomic>
#include <future>
#include <memory>
#include <string>
#include "Graphics/Components/CameraComponent.hpp"
#include "Project.hpp"

namespace Engine
{
  class Scene;
}

namespace Editor
{
  class ComponentUserScene;

  enum class EngineState
  {
    LAUNCH, //! After launch - selecting project
    NEW, //! Creating a new project
    EDIT, //! Editing a project
    PLAY //! Play mode
  };

  class Editor
  {
  public:
    std::string current_project_file_path = "";
    EngineState state = EngineState::LAUNCH;

    static bool Init();
    static bool NewProject(std::string name, const std::string& parent_folder_path);
    static bool Load(std::string project_file_path);
    static bool Unload();

    static bool BuildProject();
    static bool IsBuilding();

    static std::shared_ptr<Engine::Scene> ActiveUserScene();

    static std::shared_ptr<Editor> instance;
    std::shared_ptr<Project> project = nullptr;
    std::weak_ptr<ComponentUserScene> user_scene;
    std::string build_output; //! Read only when !IsBuilding()
    std::weak_ptr<Engine::Graphics::CameraComponent> editor_camera;

  private:
    std::future<bool> build_future;
    std::atomic<bool> building = false;
  };
} // namespace Editor
