#pragma once

#include "External/miniaudio/miniaudio.h"
#include "Util/LoggerUtil.hpp"
#include <memory>

#include <cstdint>
#include <functional>
#include <map>

namespace Engine::Sound
{
  class Sound : public std::enable_shared_from_this<Sound>
  {
  public:
    std::string path;
    std::shared_ptr<ma_sound> sound;

    void Play();
    void Pause();
    void Resume();
    void Stop();

    bool IsPlaying() const;

    bool IsPaused() const;

    float GetPosInSecs();

    void ApplyPitch(float p);

    void ApplyVolume(float v);

    float GetPosInFrames();

  private:
    bool isPaused = false;
    float pos = 0;
    ma_uint64 posf = 0;
  };

  struct Group
  {
  public:
    std::string name;
    std::shared_ptr<ma_sound_group> group;
  };

  class SoundSystem
  {
  public:
    static std::shared_ptr<SoundSystem> instance;

    static bool Init();
    static void Terminate();
    //!
    //! @param path Sound path (relative to folder resources/sounds, cannout go
    //! out.
    //! @param flags Flags. By default only the MA_SOUND_FLAG_DECODE flag is
    //! applied. To apply more, pass here (ie MA_SOUND_FLAG_ASYNC |
    //! MA_SOUND_FLAG_LOOP);
    //! @param group
    //! @return
    static std::shared_ptr<Sound>
    GetSound(std::string path, ma_uint32 flags = 0,
             std::shared_ptr<Group> group = nullptr);
    static std::shared_ptr<Group>
    GetGroup(std::string name, ma_uint32 flags = 0,
             std::shared_ptr<Group> parent_group = nullptr);

    static void PlaySound(std::shared_ptr<Sound> sound);

    static void AddShutdownHook(void* owner, std::function<void()> fn);
    static void RemoveShutdownHook(void* owner);

    std::shared_ptr<ma_engine> engine;
    std::map<std::string, std::shared_ptr<Sound>> sound_cache = {};
    std::map<std::string, std::shared_ptr<Group>> group_cache = {};
    std::map<void*, std::function<void()>> shutdown_hooks = {};
  };
} // namespace Engine::Sound
