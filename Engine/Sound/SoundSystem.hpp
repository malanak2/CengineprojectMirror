#pragma once

#include "External/miniaudio/miniaudio.h"
#include "Util/LoggerUtil.hpp"
#include <memory>

#include <cstdint>
#include <map>
#include <functional>

namespace Engine::Sound {
class Sound : public std::enable_shared_from_this<Sound>{
public:
  std::string path;
  std::shared_ptr<ma_sound> sound;

  void Play();
  void Pause();
  void Resume();
  void Stop();
  bool IsPlaying() const {
    return ma_sound_is_playing(sound.get());
  }
  bool IsPaused() const {
    return isPaused;
  }
  float GetPosInSecs() {
    if (!IsPlaying())
      return -1;
    if (isPaused)
      return pos;
    ma_sound_get_cursor_in_seconds(sound.get(), &pos);
    return pos;
  }

  void ApplyPitch(float p) {
    ma_sound_set_pitch(sound.get(), p);
  }
  void ApplyVolume(float v) {
    if (v < 0 || v > 10) {
      float clamped = std::clamp(v, 0.0f, 10.0f);
      SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Unsupported value : {}, clamping to {}", v, clamped);
      v = clamped;
    }
    ma_sound_set_volume(sound.get(), v);
  }

  float GetPosInFrames() {
    if (!IsPlaying())
      return -1;
    if (isPaused)
      return posf;
    ma_sound_get_cursor_in_pcm_frames(sound.get(), &posf);
    return posf;
  }

private:
  bool isPaused = false;
  float pos = 0;
  uint64_t posf = 0;
};
struct Group {
public:
  std::string name;
  std::shared_ptr<ma_sound_group> group;
};
class SoundSystem {
public:
  static std::shared_ptr<SoundSystem> instance;

  static bool Init();
  static void Terminate();
  //!
  //! @param path Sound path (relative to folder resources/sounds, cannout go out.
  //! @param flags Flags. By default only the MA_SOUND_FLAG_DECODE flag is applied. To apply more, pass here (ie MA_SOUND_FLAG_ASYNC | MA_SOUND_FLAG_LOOP);
  //! @param group
  //! @return
  static std::shared_ptr<Sound> GetSound(std::string path, ma_uint32 flags = 0, std::shared_ptr<Group> group = nullptr);
  static std::shared_ptr<Group> GetGroup(std::string name, ma_uint32 flags = 0, std::shared_ptr<Group> parent_group = nullptr);

  static void PlaySound(std::shared_ptr<Sound> sound);

  static void AddShutdownHook(void *owner, std::function<void()> fn);
  static void RemoveShutdownHook(void *owner);

  std::shared_ptr<ma_engine> engine;
  std::map<std::string, std::shared_ptr<Sound>> sound_cache = {};
  std::map<std::string, std::shared_ptr<Group>> group_cache = {};
  std::map<void *, std::function<void()>> shutdown_hooks = {};
  };
}