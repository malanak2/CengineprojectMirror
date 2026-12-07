#include "TestSoundComponent.hpp"

bool Editor::TestSoundComponent::IsSoundNull() const
{
  return sound == nullptr;
}

bool Editor::TestSoundComponent::CanPlay()
{
  if (!sound)
    return true;
  return !playing;
}

void
Editor::TestSoundComponent::Play()
{
  if (path == "")
  {
    return;
  }
  std::shared_ptr<Engine::Sound::Group> g;
  if (group == "")
  {
    g = nullptr;
  }
  else
  {
    g = Engine::Sound::SoundSystem::GetGroup(group);
  }
  uint32_t flags = 0;
  if (AsyncLoad)
  {
    flags |= MA_SOUND_FLAG_ASYNC;
  }
  if (Loop)
  {
    flags |= MA_SOUND_FLAG_LOOPING;
  }
  if (!ChangeablePitch)
  {
    flags |= MA_SOUND_FLAG_NO_PITCH;
  }
  auto s = Engine::Sound::SoundSystem::GetSound(path, flags, g);
  if (!s)
  {
    error = "Failed to Get sound";
    return;
  }
  sound = s;
  playing = true;
  s->Play();
  error = "None";
}

bool Editor::TestSoundComponent::CanPause()
{
  if (!sound)
    return false;
  return !IsSoundNull() && playing && !paused;
}

void
Editor::TestSoundComponent::Pause()
{
  sound->Pause();
  paused = true;
}

bool Editor::TestSoundComponent::CanUnpause()
{
  if (!sound)
    return false;
  return !IsSoundNull() && playing && paused;
}

void
Editor::TestSoundComponent::Unpause()
{
  sound->Resume();
  paused = false;
}

bool Editor::TestSoundComponent::CanStop()
{
  if (!sound)
    return false;
  return playing;
};

void
Editor::TestSoundComponent::Stop()
{
  sound->Stop();
  paused = false;
  playing = false;
}

bool Editor::TestSoundComponent::AreSomeEditorStuffDisabled()
{
  return playing;
}

void Editor::TestSoundComponent::Update()
{
  if (playing && !paused)
  {
    if (ChangeablePitch)
    {
      if (appliedPitch != pitch)
      {
        sound->ApplyPitch(pitch);
        appliedPitch = pitch;
      }
    }
    if (appliedVolume != volume)
    {
      sound->ApplyVolume(volume);
      appliedVolume = volume;
    }
  }
}
