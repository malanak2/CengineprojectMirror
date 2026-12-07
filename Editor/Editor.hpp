#pragma once
#include <memory>
#include <string>

#include "Project.hpp"

namespace Editor
{
  //!
  //! @brief The current engine state
  //! 
  enum class EngineState
  {
    LAUNCH, //! @brief After launch - selecting project
    NEW, //! @brief Creating a new project
    EDIT, //! @brief Editing a project
    PLAY //! @brief Play mode
  };

  class Editor
  {
  public:
    std::string current_project_file_path = "";
    EngineState state = EngineState::LAUNCH;


    static bool Init();
    static bool NewProject(std::string name, const std::string parent_folder_path);
    static bool Load(std::string project_file_path);
    static bool Unload();
    static std::shared_ptr<Editor> instance;

  private:
    std::shared_ptr<Project> project = nullptr;
    bool loaded = false;
  };
}
