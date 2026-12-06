#pragma once
#include "Engine.hpp"
#include "Scene.hpp"
#include "ScriptSystem.hpp"
#include "Physics/PhysicsSystem.hpp"

namespace Editor
{
  class HolderScene : public Engine::Scene
  {
  public:
    static std::shared_ptr<Scene> Load(std::string path)
    {
      auto s = std::make_shared<HolderScene>();
      auto self = s->SelfScene();
      s->scene = self;
      s->instance = std::make_shared<Engine::Object>(self);
      s->_name = "New Scene";
      s->instance->sceneobject = self;
      s->path = std::move(path);
      try {
        auto cams = s->LoadFromFile();
        s->ResolveName();
        s->FinalizeCameras(cams);
        return s;
      } catch (std::exception &e)
      {
        return nullptr;
      }
    }
    std::shared_ptr<Scene> GetRootScene() override
    {
      return std::static_pointer_cast<Scene>(this->shared_from_this());
    }
    std::weak_ptr<SceneObject> GetParent() const override
    {
      return std::weak_ptr<SceneObject>();
    }
    
    
    void Update() override {}
    void OnEnable() override {}
    void OnDisable(bool ignoreState) override {}
    void EarlySetup() override {}
    void Setup() override {}
    void End() override {}
    void LateEnd() override {}
    
    
    void SUpdate()
    {
      Scene::Update();
    }
    void SOnEnable()
    {
      Scene::OnEnable();
    }
    void SOnDisable(bool ignoreState = true)
    {
      Scene::OnDisable(ignoreState);
    }
    
    void SEarlySetup()
    {
      Scene::EarlySetup();
    }
    void SSetup()
    {
      Scene::Setup();
    }
    void SEnd()
    {
      Scene::End();
    }
    void SLateEnd()
    {
      Scene::LateEnd();
    }
    std::shared_ptr<Scene> SGetRootScene()
    {
      return Scene::GetRootScene();
    }
    Engine::JsonFileBase ToJson() override
    {
      if (Parent.lock())
        return ReferenceToJson();
      return FileToJson();
    }
    static std::shared_ptr<HolderScene> CreateFromJson(
    const Engine::JsonFileBase& js,
    const std::shared_ptr<Engine::Scene>& owner,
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
    Engine::JsonFileBase Snapshot()
    {
      return FileToJson();
    }
    static std::shared_ptr<HolderScene> CreateFromSnapshot(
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
  };
  class [[=Engine::Attr::Script{}]] ComponentUserScene : public Engine::IComponent
  {
    REGISTER_CLASS(ComponentUserScene)
  public:
    
    [[=Engine::Attr::Editor{}]]
    [[=Engine::Attr::ReadOnly{}]]
    bool isPlaying = false;
    
    [[=Engine::Attr::Editor{}]]
    [[=Engine::Attr::ReadOnly{}]]
    bool isPaused = false;
    
    [[=Engine::Attr::Editor{}]]
    [[=Engine::Attr::ReadOnly{}]]
    bool isLoaded = false;
    
    void EarlySetup() override
    {
      Engine::Engine::isSimulationEnabled = false;
    }

    void Setup() override
    {
    }

    void OnEnable() override
    {
      Load();
    }

    void OnDisable() override
    {
      if (isPlaying) {
        scenePlayHolder->SOnDisable();
      }
      if (isLoaded) {
        Unload();
      }
    }

    void Update() override
    {
      if (isLoaded && isPlaying && !isPaused)
      {
        for (const auto& var : scenePlayHolder->Children) var->Update();
      }
    }

    [[=Engine::Attr::Editor{.isDisabled = ^^isPlaying}]]
    void Play()
    {
      if (isPlaying)
      {
        SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to play when already in play mode");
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
        SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to build play scene: {}", e.what());
        scenePlayHolder = nullptr;
        return;
      }
      scenePlayHolder->saveable = false;
      // We manage this from here, so it would kinda be not great if the engine did what it is supposed to do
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

    bool CanPause() const
    {
      return !isPaused && isPlaying;
    }
    [[=Engine::Attr::Editor{.isDisabled = ^^CanPause, .invertDisabled = true}]]
    void Pause()
    {
      isPaused = true;

      Engine::Engine::isSimulationEnabled = false;
    }
    bool CanUnpause() const
    {
      return isPaused && isPlaying;
    }
    [[=Engine::Attr::Editor{.isDisabled = ^^CanUnpause, .invertDisabled = true}]]
    void Unpause()
    {
      isPaused = false;

      Engine::Engine::isSimulationEnabled = true;
    }

    [[=Engine::Attr::Editor{.isDisabled = ^^isPlaying, .invertDisabled = true}]]
    void Stop()
    {
      if (!isPlaying)
      {
        SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Tried to stop when not in play mode");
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
    bool CanLoad() const
    {
      return !isPlaying && !isLoaded;
    }
    [[=Engine::Attr::Editor{.isDisabled = ^^CanLoad, .invertDisabled = true}]]
    void Load()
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
    bool CanUnload() const
    {
      return !isPlaying && isLoaded;
    }
    [[=Engine::Attr::Editor{.isDisabled = ^^CanUnload, .invertDisabled = true}]]
    void Unload()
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

    

    [[=Engine::Attr::Editor{}]]
    [[=Engine::Attr::ReadOnly{}]]
    std::string* ptrpath;

    [[=Engine::Attr::Editor{}]]
    [[=Engine::Attr::Serialize{}]]
    std::string path;
    bool CanSave() const {
      return isLoaded && !isPlaying;
    }
    [[=Engine::Attr::Editor{.isDisabled = ^^CanSave, .invertDisabled = true}]]
    void Save() {
      if (isLoaded && !isPlaying)
        sceneHolder->Save(true);
    }
  private:
    std::shared_ptr<HolderScene> sceneHolder;
    bool hasDisabled = false;
    std::shared_ptr<HolderScene> scenePlayHolder;
  };
}
