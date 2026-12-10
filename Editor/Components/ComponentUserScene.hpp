#pragma once
#include "Engine.hpp"
#include "Physics/PhysicsSystem.hpp"
#include "Scene.hpp"
#include "ScriptSystem.hpp"

namespace Editor
{
  class HolderScene : public Engine::Scene
  {
  public:
    static std::shared_ptr<Scene> Load(std::string path);

    std::shared_ptr<Scene> GetRootScene() override;

    std::weak_ptr<SceneObject> GetParent() const override;

    void Update() override;

    void OnEnable() override;

    void OnDisable(bool ignoreState) override;

    void EarlySetup() override;

    void Setup() override;

    void End() override;

    void LateEnd() override;

    void SUpdate();

    void SOnEnable();

    void SOnDisable(bool ignoreState = true);

    void SEarlySetup();

    void SSetup();

    void SEnd();

    void SLateEnd();

    std::shared_ptr<Scene> SGetRootScene();

    Engine::JsonFileBase ToJson() override;

    static std::shared_ptr<HolderScene>
    CreateFromJson(const Engine::JsonFileBase& js,
                   const std::shared_ptr<Engine::Scene>& owner,
                   const std::shared_ptr<Engine::SceneObject>& parent,
                   Engine::CameraList& cams);

    Engine::JsonFileBase Snapshot();

    static std::shared_ptr<HolderScene>
    CreateFromSnapshot(const Engine::JsonFileBase& snapshot,
                       const std::string& path,
                       const std::shared_ptr<Engine::SceneObject>& parent,
                       Engine::CameraList& cams);
  };

  class[[= Engine::Attr::Script{.hideInEditor = true}]] ComponentUserScene
    : public Engine::IComponent
  {
    REGISTER_CLASS(ComponentUserScene)
  public:
    [[= Engine::Attr::Editor{}]][[= Engine::Attr::ReadOnly{}]] bool isPlaying =
      false;

    [[= Engine::Attr::Editor{}]][[= Engine::Attr::ReadOnly{}]] bool isPaused =
      false;

    [[= Engine::Attr::Editor{}]][[= Engine::Attr::ReadOnly{}]] bool isLoaded =
      false;

    void EarlySetup() override;

    void Setup() override;

    void OnEnable() override;

    void OnDisable() override;

    void Update() override;

    [[= Engine::Attr::Editor{.isDisabled = ^^isPlaying}]] void Play();

    bool CanPause() const;

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanPause,
      .invertDisabled = true
    }]] void Pause();

    bool CanUnpause() const;

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanUnpause,
      .invertDisabled = true
    }]] void Unpause();

    [[= Engine::Attr::Editor{
      .isDisabled = ^^isPlaying,
      .invertDisabled = true
    }]] void Stop();

    bool CanLoad() const;

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanLoad,
      .invertDisabled = true
    }]] void Load();

    bool CanUnload() const;

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanUnload,
      .invertDisabled = true
    }]] void Unload();

    [[= Engine::Attr::Editor{}]][[= Engine::Attr::ReadOnly{}]] std::string
    * ptrpath;

    [[= Engine::Attr::Editor{}]][[= Engine::Attr::Serialize{}]] std::string path;

    bool CanSave() const;

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanSave,
      .invertDisabled = true
    }]] void Save();

    std::shared_ptr<HolderScene> GetActiveScene() const;
    void HotUnload();
    void HotRestore();

  private:
    std::shared_ptr<HolderScene> sceneHolder;
    bool hasDisabled = false;
    std::shared_ptr<HolderScene> scenePlayHolder;
    std::optional<Engine::JsonFileBase> hotSnapshot;
    void LoadFrom(const Engine::JsonFileBase* snapshot);
  };
} // namespace Editor
