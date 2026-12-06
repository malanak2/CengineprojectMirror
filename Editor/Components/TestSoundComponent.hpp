#pragma once
#include "ScriptSystem.hpp"
#include "Sound/SoundSystem.hpp"

namespace Editor {
class [[=Engine::Attr::Script{}]] TestSoundComponent : public Engine::IComponent {
  REGISTER_CLASS(TestSoundComponent);
public:
  bool IsSoundNull() const {
    return sound == nullptr;
  }
  bool CanPlay() {
    if (!sound) return true;
    return !playing;
  }
  [[=Engine::Attr::Editor{.isDisabled = ^^CanPlay, .invertDisabled = true}]]
  void Play() {
    if (path == "") {
      return;
    }
    std::shared_ptr<Engine::Sound::Group> g;
    if (group == "") {
      g = nullptr;
    } else {
      g = Engine::Sound::SoundSystem::GetGroup(group);
    }
    uint32_t flags= 0;
    if (AsyncLoad) {
      flags |= MA_SOUND_FLAG_ASYNC;
    }
    if (Loop) {
      flags |= MA_SOUND_FLAG_LOOPING;
    }
    if (!ChangeablePitch) {
      flags |= MA_SOUND_FLAG_NO_PITCH;
    }
    auto s = Engine::Sound::SoundSystem::GetSound(path, flags, g);
    if (!s) {
      error = "Failed to Get sound";
      return;
    }
    sound = s;
    playing = true;
    s->Play();
    error = "None";
  }
  bool CanPause() {
    if (!sound) return false;
    return !IsSoundNull() && playing && !paused;
  }
  [[=Engine::Attr::Editor{
    .isDisabled = ^^CanPause,
    .invertDisabled = true
  }]]
  void Pause() {
    sound->Pause();
    paused = true;
  }

  bool CanUnpause() {
    if (!sound) return false;
    return !IsSoundNull() && playing && paused;
  }
  [[=Engine::Attr::Editor{
    .isDisabled = ^^CanUnpause,
    .invertDisabled = true
  }]]
  void Unpause() {
    sound->Resume();
    paused = false;
  }
  bool CanStop() {
    if (!sound) return false;
    return playing;
  };

  [[=Engine::Attr::Editor{
    .isDisabled = ^^CanStop,
    .invertDisabled = true
  }]]
  void Stop() {
    sound->Stop();
    paused = false;
    playing = false;
  }


  std::shared_ptr<Engine::Sound::Sound> sound = nullptr;
  [[=Engine::Attr::Editor{}]][[=Engine::Attr::ReadOnly{}]] bool playing = false;
  [[=Engine::Attr::Editor{}]][[=Engine::Attr::ReadOnly{}]] bool paused = false;

  bool AreSomeEditorStuffDisabled() {
    return playing;
  }
  [[=Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]] [[=Engine::Attr::Serialize{}]] std::string path = "";
  [[=Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]] [[=Engine::Attr::Serialize{}]] std::string group = "";
  [[=Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]] [[=Engine::Attr::Serialize{}]] bool AsyncLoad = false;
  [[=Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]] [[=Engine::Attr::Serialize{}]] bool Loop = false;
  [[=Engine::Attr::Editor{.isDisabled = ^^AreSomeEditorStuffDisabled}]] [[=Engine::Attr::Serialize{}]] bool ChangeablePitch = false;
  float appliedPitch = 1.0f;
  [[=Engine::Attr::Editor{.isDisabled = ^^ChangeablePitch, .invertDisabled = true}]][[=Engine::Attr::Range{0.1, 10}]] float pitch = 1.0f;

  float appliedVolume = 1.0f;
  [[=Engine::Attr::Editor{.isDisabled = ^^ChangeablePitch, .invertDisabled = true}]][[=Engine::Attr::Range{0.0, 1}]] float volume = 1.0f;
  void Update() override {
    if (playing && !paused) {
      if (ChangeablePitch) {
        if (appliedPitch != pitch) {
          sound->ApplyPitch(pitch);
          appliedPitch = pitch;
        }
      }
      if (appliedVolume != volume) {
        sound->ApplyVolume(volume);
        appliedVolume = volume;
      }
    }
  }
  [[=Engine::Attr::Editor{}]] [[=Engine::Attr::ReadOnly{}]] std::string error = "None";

};
}