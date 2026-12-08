#include "Editor.hpp"

#include <spdlog/spdlog.h>

#include "Components/ComponentUserScene.hpp"
#include "Engine.hpp"
#include "Project.hpp"
#include "RecentProjects.hpp"
#include <functional>
#include <netinet/in.h>

#include "Config/Config.hpp"
#include "Util/FileUtil.hpp"
#include "Util/LoggerUtil.hpp"

#define INST_GUARD(ret)                                                                                  \
  if (instance == nullptr)                                                                               \
  {                                                                                                      \
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Called {} before Editor::Init()", __FUNCTION__);            \
    return ret;                                                                                          \
  }

namespace
{
  std::shared_ptr<Engine::Scene> LoadEditorScene(const Project& project,
                                                 std::weak_ptr<Editor::ComponentUserScene>& userScene,
                                                 std::shared_ptr<Engine::Graphics::CameraComponent>& editorCam)
  {
    std::string projectRoot = FileUtil::project_path;
    FileUtil::project_path = "";
    auto scene = Engine::Scene::Load(Config::inst->defaults->StartupScenePath);
    FileUtil::project_path = projectRoot;
    if (scene == nullptr)
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load editor scene {}",
                          Config::inst->defaults->StartupScenePath);
      return nullptr;
    }

    scene->saveable = false;

    const std::string userScenePath = "scenes/" + project.default_scene;
    int patched = 0;
    for (auto so : scene->Children)
    {
      if (so->instance)
      {
        if (auto c = so->instance->GetComponent<Editor::ComponentUserScene>())
        {
          c->path = userScenePath;
          if (userScene.expired()) userScene = c;
          ++patched;
        }
        if (auto c = so->instance->GetComponent<Engine::Graphics::CameraComponent>())
        {
          editorCam = so->instance->GetComponent<Engine::Graphics::CameraComponent>();
          ++patched;
        }
      }
    }
    if (patched != 2)
      SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER,
                       "Editor scene has an invalid amount of required components (CUserScene / CameraC) - the project scene won't be shown");

    SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Editor scene: patched {} ComponentUserScene(s) -> '{}' (project root '{}')",
                       patched, userScenePath, FileUtil::project_path);

    return scene;
  }

  void StartScene(const std::shared_ptr<Engine::Scene>& scene)
  {
    Engine::Engine::instance->current_scene = scene;
    scene->EarlySetup();
    scene->Setup();
    scene->OnEnable();
  }
} // namespace

std::shared_ptr<Editor::Editor> Editor::Editor::instance = nullptr;

bool Editor::Editor::Init()
{
  if (instance != nullptr) return false;
  instance = std::make_shared<Editor>();
  instance->state = EngineState::LAUNCH;
  return true;
}

bool Editor::Editor::NewProject(std::string name, const std::string& parent_folder_path)
{
  INST_GUARD(false);
  if (instance->project != nullptr)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to create a project while one was loaded");
    return false;
  }
  auto created = Project::New(std::move(name), parent_folder_path);
  if (created == nullptr) return false;
  return Load(created->ProjectFile().string());
}

bool Editor::Editor::Load(std::string project_file_path)
{
  INST_GUARD(false);
  if (instance->project != nullptr)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to load a project while one was loaded");
    return false;
  }
  auto p = Project::Load(project_file_path);
  if (p == nullptr) return false;

  p->Use();
  instance->project = p;
  instance->current_project_file_path = project_file_path;

  if (auto e = Engine::Engine::instance; e != nullptr)
  {
    std::weak_ptr<ComponentUserScene> userScene;
    std::shared_ptr<Engine::Graphics::CameraComponent> camComp = nullptr;
    auto editorScene = LoadEditorScene(*p, userScene, camComp);
    if (editorScene == nullptr || camComp == nullptr)
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load the editor scene");
      FileUtil::project_path = "";
      instance->project = nullptr;
      instance->current_project_file_path = "";
      return false;
    }
    if (e->current_scene) e->current_scene->Unload();
    StartScene(editorScene);
    instance->user_scene = userScene;
    instance->editor_camera = camComp;
    auto& cams = editorScene->cameras;
    if (std::find(cams.begin(), cams.end(), camComp) == cams.end())
      cams.push_back(camComp);
    editorScene->camera = camComp;
    SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Editor scene cameras: {}",
                       editorScene->cameras.size());
  }
  RecentProjects::Add(p->project_info.name, project_file_path);
  instance->state = EngineState::EDIT;
  return true;
}

bool Editor::Editor::Unload()
{
  INST_GUARD(false);
  if (instance->project == nullptr)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to unload with no project loaded");
    return false;
  }
  if (IsBuilding())
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Cannot unload while building");
    return false;
  }
  if (auto e = Engine::Engine::instance; e && e->current_scene)
  {
    e->current_scene->Unload();
    auto empty = Engine::Scene::Create();
    empty->FinalizeCameras({});
    StartScene(empty);
  }
  FileUtil::project_path = "";
  instance->project = nullptr;
  instance->user_scene.reset();
  instance->editor_camera.reset();
  instance->current_project_file_path = "";
  instance->state = EngineState::LAUNCH;
  return true;
}

bool Editor::Editor::BuildProject()
{
  INST_GUARD(false);
  if (!instance->project || IsBuilding()) return false;
  instance->project->Save();
  instance->build_output.clear();
  instance->building = true;
  instance->build_future = std::async(std::launch::async, []
  {
    bool ok = instance->project->Build(&instance->build_output);
    instance->building = false;
    return ok;
  });
  return true;
}

bool Editor::Editor::IsBuilding()
{
  return instance && instance->building;
}

std::shared_ptr<Engine::Scene> Editor::Editor::ActiveUserScene()
{
  if (!instance) return nullptr;
  auto user = instance->user_scene.lock();
  return user ? user->GetActiveScene() : nullptr;
}
