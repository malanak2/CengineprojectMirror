#pragma once
#include "ScriptSystem.hpp"
#include "Sound/SoundSystem.hpp"

namespace Editor
{
  class[[= Engine::Attr::Script{}]] TestSoundComponent
    : public Engine::IComponent
  {
    REGISTER_CLASS(TestSoundComponent);

  public:
    bool IsSoundNull() const;

    bool CanPlay();

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanPlay,
      .invertDisabled = true
    }]] void Play();

    bool CanPause();

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanPause,
      .invertDisabled = true
    }]] void Pause();

    bool CanUnpause();

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanUnpause,
      .invertDisabled = true
    }]] void Unpause();

    bool CanStop();

    [[= Engine::Attr::Editor{
      .isDisabled = ^^CanStop,
      .invertDisabled = true
    }]] void Stop();

    std::shared_ptr<Engine::Sound::Sound> sound = nullptr;
    [[= Engine::Attr::Editor{}]][[= Engine::Attr::ReadOnly{}]] bool playing =
      false;
    [[= Engine::Attr::Editor{}]][[= Engine::Attr::ReadOnly{}]] bool paused =
      false;

    bool AreSomeEditorStuffDisabled();

    [[= Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]]
    [[= Engine::Attr::Serialize{}]] std::string path = "";
    [[= Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]]
    [[= Engine::Attr::Serialize{}]] std::string group = "";
    [[= Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]]
    [[= Engine::Attr::Serialize{}]] bool AsyncLoad = false;
    [[= Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]]
    [[= Engine::Attr::Serialize{}]] bool Loop = false;
    [[= Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]]
    [[= Engine::Attr::Serialize{}]] bool ChangeablePitch = false;
    float appliedPitch = 1.0f;
    [[= Engine::Attr::Editor{
      .isDisabled = ^^ChangeablePitch,
      .invertDisabled = true
    }]][[= Engine::Attr::Range{0.1, 10}]] float pitch =
      1.0f;

    float appliedVolume = 1.0f;
    [[= Engine::Attr::Editor{
      .isDisabled = ^^ChangeablePitch,
      .invertDisabled = true
    }]][[= Engine::Attr::Range{0.0, 1}]] float volume =
      1.0f;

    void Update() override;

    [[= Engine::Attr::Editor{}]][[= Engine::Attr::ReadOnly{}]] std::string error =
      "None";
  };
} // namespace Editor
