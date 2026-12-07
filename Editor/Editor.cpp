#include "Editor.hpp"

#include <spdlog/spdlog.h>

#include "Project.hpp"
#include "Util/LoggerUtil.hpp"

#define INST_GUARD(ret)                                                                                                                             \
  if (instance == nullptr)                                                                                                                          \
  {                                                                                                                                                 \
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Tried to call {} with instance uninitialized, please call Editor::Init() first.", __FUNCTION__ );      \
    return ret;                                                                                                                                     \
  }

std::shared_ptr<Editor::Editor> Editor::Editor::instance = nullptr;

bool Editor::Editor::Init()
{
  if (instance != nullptr)
  {
    return false;
  }
  instance = std::make_shared<Editor>();
  instance->state = EngineState::LAUNCH;
  return true;
}

bool Editor::Editor::NewProject(std::string name, const std::string parent_folder_path)
{
  INST_GUARD(false);
  if (instance->current_project_file_path != "")
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to create another project while one was already loaded");
    return false;
  }
  instance->project = Project::New(std::move(name), parent_folder_path);
  instance->current_project_file_path = instance->project->;
}

bool Editor::Editor::Load(std::string project_file_path)
{
  INST_GUARD(false);
  if (instance->current_project_file_path != "")
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to load another project while one was already loaded");
    return false;
  }

  instance->project = Project::Load(project_file_path);
  if (instance->project == nullptr)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER. "Failed to load project at {}", project_file_path);
    return false;
  }
  instance->current_project_file_path = project_file_path;
  // TODO: Load scene etc.
  return true;
}

bool Editor::Editor::Unload()
{
  INST_GUARD(false);
  if (instance->current_project_file_path == "")
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to unload a project while one was not loaded");
    return false;
  }
  // TODO: Add stuff like unloading scene etc.
  instance->project = nullptr;
  instance->current_project_file_path = "";

  return true;
}
