#include "ComponentUserScene.hpp"

#include "Editor.hpp"
#include "HotScript.hpp"
#include "ScriptHotReload.hpp"
#include "Util/FileUtil.hpp"

std::shared_ptr<Engine::Scene> Editor::HolderScene::Load(std::string path)
{
  auto s = std::make_shared<HolderScene>();
  auto self = s->SelfScene();
  s->scene = self;
  s->instance = std::make_shared<Engine::Object>(self);
  s->_name = "New Scene";
  s->instance->sceneobject = self;
  s->path = std::move(path);
  try
  {
    auto cams = s->LoadFromFile();
    s->ResolveName();
    s->FinalizeCameras(cams);
    return s;
  }
  catch (std::exception& e)
  {
    return nullptr;
  }
}

std::shared_ptr<Engine::Scene> Editor::HolderScene::GetRootScene()
{
  return std::static_pointer_cast<Scene>(this->shared_from_this());
}

std::weak_ptr<Engine::SceneObject> Editor::HolderScene::GetParent() const
{
  return std::weak_ptr<SceneObject>();
}

void Editor::HolderScene::SUpdate() { Scene::Update(); }

void Editor::HolderScene::Update()
{
}

void Editor::HolderScene::OnEnable()
{
}

void Editor::HolderScene::OnDisable(bool ignoreState)
{
}

void Editor::HolderScene::EarlySetup()
{
}

void Editor::HolderScene::Setup()
{
}

void Editor::HolderScene::End()
{
}

void Editor::HolderScene::LateEnd()
{
}

void Editor::HolderScene::SOnEnable() { Scene::OnEnable(); }

void Editor::HolderScene::SOnDisable(bool ignoreState)
{
  Scene::OnDisable(ignoreState);
}

void Editor::HolderScene::SEarlySetup() { Scene::EarlySetup(); }
void Editor::HolderScene::SSetup() { Scene::Setup(); }
void Editor::HolderScene::SEnd() { Scene::End(); }
void Editor::HolderScene::SLateEnd() { Scene::LateEnd(); }

std::shared_ptr<Engine::Scene> Editor::HolderScene::SGetRootScene()
{
  return Scene::GetRootScene();
}

Engine::JsonFileBase Editor::HolderScene::ToJson()
{
  if (Parent.lock())
    return ReferenceToJson();
  return FileToJson();
}

std::shared_ptr<Editor::HolderScene> Editor::HolderScene::CreateFromJson(
  const Engine::JsonFileBase& js, const std::shared_ptr<Engine::Scene>& owner,
  const std::shared_ptr<Engine::SceneObject>& parent,
  Engine::CameraList& cams)
{
  auto s = std::make_shared<HolderScene>();
  auto self = s->SelfScene();
  s->scene = self;
  s->instance = std::make_shared<Engine::Object>(self);
  s->instance->sceneobject = self;
  s->_name = "New Scene";
  cams = s->FromJson(js, owner, parent);
  return s;
}

Engine::JsonFileBase Editor::HolderScene::Snapshot() { return FileToJson(); }

std::shared_ptr<Editor::HolderScene> Editor::HolderScene::CreateFromSnapshot(
  const Engine::JsonFileBase& snapshot, const std::string& path,
  const std::shared_ptr<Engine::SceneObject>& parent,
  Engine::CameraList& cams)
{
  auto s = std::make_shared<HolderScene>();
  auto self = s->SelfScene();
  s->scene = self;
  s->instance = std::make_shared<Engine::Object>(self);
  s->instance->sceneobject = self;
  s->_name = "New Scene";
  s->path = path;
  s->SetParent(parent);
  cams = s->LoadFromJson(json(snapshot));
  s->ResolveName();
  return s;
}

void Editor::ComponentUserScene::EarlySetup()
{
  Engine::Engine::isSimulationEnabled = false;
}

void Editor::ComponentUserScene::Setup()
{
}

void Editor::ComponentUserScene::OnEnable()
{
  ScriptHotReload::Init(Editor::Editor::instance->project->ResourcesPath() / ".." / "srcs");
  ScriptHotReload::Reload();
  Load();
}

void Editor::ComponentUserScene::OnDisable()
{
  if (isPlaying)
  {
    Stop();
  }
  if (isLoaded)
  {
    Unload();
  }
  ScriptHotReload::Terminate();
}

void Editor::ComponentUserScene::Update()
{
  if (isLoaded && isPlaying && !isPaused)
  {
    for (const auto& var : scenePlayHolder->Children)
      var->Update();
  }
}

void
Editor::ComponentUserScene::Play()
{
  if (isPlaying)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER,
                       "Tried to play when already in play mode");
    return;
  }
  if (!isLoaded)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Cannot play when not loaded");
    return;
  }
  Engine::CameraList cams;
  try
  {
    auto snapshot = sceneHolder->Snapshot();
    scenePlayHolder = HolderScene::CreateFromSnapshot(
      snapshot, sceneHolder->path, object.lock()->sceneobject.lock(), cams);
  }
  catch (const std::exception& e)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to build play scene: {}",
                        e.what());
    scenePlayHolder = nullptr;
    return;
  }
  scenePlayHolder->saveable = false;
  // We manage this from here, so it would kinda be not great if the engine did
  // what it is supposed to do
  scenePlayHolder->isEnabled = false;
  scenePlayHolder->_name = "User scene play mode holder";
  sceneHolder->SOnDisable();
  scenePlayHolder->SEarlySetup();
  scenePlayHolder->SSetup();
  scenePlayHolder->SOnEnable();
  isPlaying = true;
  isPaused = false;
  Engine::Engine::isSimulationEnabled = true;
}

bool Editor::ComponentUserScene::CanPause() const
{
  return !isPaused && isPlaying;
}

void
Editor::ComponentUserScene::Pause()
{
  isPaused = true;

  Engine::Engine::isSimulationEnabled = false;
}

bool Editor::ComponentUserScene::CanUnpause() const
{
  return isPaused && isPlaying;
}

void
Editor::ComponentUserScene::Unpause()
{
  isPaused = false;

  Engine::Engine::isSimulationEnabled = true;
}

void
Editor::ComponentUserScene::Stop()
{
  if (!isPlaying)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER,
                       "Tried to stop when not in play mode");
    return;
  }
  scenePlayHolder->SOnDisable();
  scenePlayHolder->SEnd();
  scenePlayHolder->SLateEnd();
  object.lock()->scene.lock()->RemoveObjectCascade(scenePlayHolder);

  scenePlayHolder = nullptr;
  Engine::Engine::isSimulationEnabled = false;
  sceneHolder->SOnEnable();
  isPlaying = false;
}

bool Editor::ComponentUserScene::CanLoad() const
{
  return !isPlaying && !isLoaded;
}

void
Editor::ComponentUserScene::Load()
{
  if (isPlaying)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Cannot load scene while playing");
    return;
  }

  if (isLoaded)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Cannot load when loaded");
    return;
  }
  sceneHolder = std::static_pointer_cast<HolderScene>(HolderScene::Load(path));
  if (sceneHolder == nullptr)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to load scene, but nullptr");
    return;
  }
  sceneHolder->SetParent(object.lock()->sceneobject.lock());
  ptrpath = &sceneHolder->path;
  // We will manage the object here - no checking if it is enabled needed;
  sceneHolder->saveable = false;
  sceneHolder->_name = "User scene holder";
  sceneHolder->isEnabled = false;
  sceneHolder->SEarlySetup();
  sceneHolder->SSetup();
  sceneHolder->SOnEnable();
  isLoaded = true;
}

bool Editor::ComponentUserScene::CanUnload() const
{
  return !isPlaying && isLoaded;
}

void
Editor::ComponentUserScene::Unload()
{
  if (isPlaying)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Cannot unload scene while playing");
    return;
  }
  if (!isLoaded)
  {
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Cannot unload when not loaded");
    return;
  }
  sceneHolder->SOnDisable();
  sceneHolder->SEnd();
  sceneHolder->SLateEnd();
  auto root = sceneHolder->SGetRootScene();
  std::erase_if(root->cameras, [&](const auto& cam)
  {
    auto o = cam->object.lock();
    return !o || sceneHolder->isInside(o->sceneobject.lock());
  });

  sceneHolder->Children.clear();
  root->RemoveObjectCascade(sceneHolder);
  sceneHolder = nullptr;
  ptrpath = nullptr;
  isLoaded = false;
}

bool Editor::ComponentUserScene::CanSave() const
{
  return isLoaded && !isPlaying;
}

void
Editor::ComponentUserScene::Save()
{
  if (isLoaded && !isPlaying)
    sceneHolder->Save(true);
}

std::shared_ptr<Editor::HolderScene> Editor::ComponentUserScene::GetActiveScene() const
{
  if (isPlaying && scenePlayHolder)
    return scenePlayHolder;
  return isLoaded ? sceneHolder : nullptr;
}
