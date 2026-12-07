#include "ComponentVideoPlayer.hpp"
#include "Object.hpp"
#include "Sound/SoundSystem.hpp"

namespace Engine::Video
{
  void ComponentVideoPlayer::StartPlayback()
  {
    std::shared_ptr<Sound::Group> g =
      group.empty() ? nullptr : Sound::SoundSystem::GetGroup(group);
    userPaused = !autoplay;
    if (!player.Load(path, loop, userPaused, g))
    {
      error = "Failed to load video";
      return;
    }
    error = "None";
    appliedVolume = -1.0f;
    if (match_aspect && player.Height() > 0)
    {
      if (auto obj = object.lock())
        obj->scale.x = obj->scale.y * static_cast<float>(player.Width()) /
          static_cast<float>(player.Height());
    }
  }

  void ComponentVideoPlayer::OnEnable()
  {
    ComponentRenderable::OnEnable();
    if (player.IsLoaded())
    {
      if (!userPaused)
        player.Resume();
      return;
    }
    if (!path.empty())
      StartPlayback();
  }

  void ComponentVideoPlayer::OnDisable()
  {
    player.Pause();
    ComponentRenderable::OnDisable();
  }

  void ComponentVideoPlayer::Update()
  {
    if (!player.IsLoaded())
      return;
    if (appliedVolume != volume)
    {
      if (auto s = player.GetSound())
        s->ApplyVolume(volume);
      appliedVolume = volume;
    }
    player.SetLoop(loop);
    player.Update();
  }

  void ComponentVideoPlayer::End() { player.Unload(); }

  void ComponentVideoPlayer::Restart()
  {
    if (!path.empty())
      StartPlayback();
  }

  void ComponentVideoPlayer::Pause()
  {
    userPaused = true;
    player.Pause();
  }

  void ComponentVideoPlayer::Resume()
  {
    userPaused = false;
    player.Resume();
  }
} // namespace Engine::Video
