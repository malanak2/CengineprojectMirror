#include "SoundSystem.hpp"

#include "Util/EnumToString.hpp"
#include "Util/FileUtil.hpp"
#include "Util/LoggerUtil.hpp"

#include <meta>

using namespace Engine::Sound;

void Sound::Play()
{
  if (IsPlaying())
    return;
  pos = ma_engine_get_time_in_milliseconds(SoundSystem::instance->engine.get());
  posf = ma_engine_get_time_in_pcm_frames(SoundSystem::instance->engine.get());
  ma_sound_seek_to_second(sound.get(), 0);
  SoundSystem::PlaySound(shared_from_this());
}

void Sound::Pause()
{
  if (!IsPlaying() || isPaused)
  {
    return;
  }
  ma_sound_get_cursor_in_seconds(sound.get(), &pos);
  ma_sound_get_cursor_in_pcm_frames(sound.get(), &posf);
  ma_sound_stop(sound.get());
  isPaused = true;
  SPDLOG_LOGGER_DEBUG(ENGINE_UTIL_LOGGER, "Paused sound, Seconds: {}, Frames: {}", pos, posf);
}

void Sound::Resume()
{
  if (IsPlaying() || !isPaused)
    return;
  ma_sound_seek_to_pcm_frame(sound.get(), posf);
  ma_sound_start(sound.get());
  isPaused = false;
  SPDLOG_LOGGER_DEBUG(ENGINE_UTIL_LOGGER, "Resumed sound, Frames: {}", posf);
}

void Sound::Stop()
{
  if (!IsPlaying() && !isPaused)
  {
    return;
  }
  if (!isPaused)
  {
    ma_sound_stop(sound.get());
  }
  isPaused = false;
}

std::shared_ptr<SoundSystem> SoundSystem::instance = nullptr;

bool SoundSystem::Init()
{
  // Assume duplicate initialization
  if (instance != nullptr)
    return true;
  instance = std::make_shared<SoundSystem>();
  instance->engine = std::make_shared<ma_engine>();
  ma_result res = ma_engine_init(NULL, instance->engine.get());
  if (res != MA_SUCCESS)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to initialize miniaudio: {}", Util::enum_to_string(res));
    return false;
  }
  return true;
}


std::shared_ptr<Sound> SoundSystem::GetSound(std::string path, ma_uint32 flags, std::shared_ptr<Group> group)
{
  if (!instance)
    return nullptr;
  if (instance->sound_cache.contains(path))
  {
    return instance->sound_cache.at(path);
  }
  std::shared_ptr<ma_sound> sound = std::make_shared<ma_sound>();
  flags |= MA_SOUND_FLAG_DECODE;
  auto res = ma_sound_init_from_file(instance->engine.get(), (FileUtil::sanitizePath("sounds/" + path)).c_str(), flags,
                                     group ? group->group.get() : nullptr, NULL, sound.get());
  if (res != MA_SUCCESS)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to open sound at {} - {}",
                        ( FileUtil::sanitizePath("sounds/" + path)), Util::enum_to_string(res));
    return nullptr;
  }

  // Source - https://stackoverflow.com/a/7850160
  // Posted by Sarfaraz Nawaz
  // Retrieved 2026-12-06, License - CC BY-SA 3.0
  std::stringstream ss;
  ss << path << fmt::to_string(group ? group->name : "null") << fmt::to_string(flags);
  std::string index = ss.str();
  auto s = std::make_shared<Sound>();
  s->sound = sound;
  s->path = index;
  instance->sound_cache.insert(std::make_pair(index, s));
  return s;
}

std::shared_ptr<Group> SoundSystem::GetGroup(std::string name, ma_uint32 flags, std::shared_ptr<Group> parent_group)
{
  if (!instance)
    return nullptr;
  if (instance->group_cache.contains(name))
    return instance->group_cache.at(name);
  auto g = std::make_shared<ma_sound_group>();
  auto r = ma_sound_group_init(instance->engine.get(), flags, parent_group ? parent_group->group.get() : nullptr,
                               g.get());
  if (r != MA_SUCCESS)
  {
    return nullptr;
  }

  // Source - https://stackoverflow.com/a/7850160
  // Posted by Sarfaraz Nawaz
  // Retrieved 2026-12-06, License - CC BY-SA 3.0
  std::stringstream ss;
  ss << name << fmt::to_string(parent_group ? parent_group->name : "null") << fmt::to_string(flags);
  std::string index = ss.str();
  auto s = std::make_shared<Group>();
  s->group = g;
  s->name = index;
  instance->group_cache.insert(std::make_pair(index, s));
  return s;
}

void SoundSystem::PlaySound(std::shared_ptr<Sound> sound)
{
  if (!instance || !sound)
  {
    return;
  }
  ma_sound_start(sound->sound.get());
}

void SoundSystem::AddShutdownHook(void* owner, std::function<void()> fn)
{
  if (instance)
    instance->shutdown_hooks[owner] = std::move(fn);
}

void SoundSystem::RemoveShutdownHook(void* owner)
{
  if (instance)
    instance->shutdown_hooks.erase(owner);
}

void SoundSystem::Terminate()
{
  if (instance)
  {
    auto hooks = std::move(instance->shutdown_hooks);
    instance->shutdown_hooks.clear();
    for (auto& [owner, fn] : hooks)
      fn();
    SPDLOG_LOGGER_DEBUG(ENGINE_UTIL_LOGGER, "Uninitializing sounds ({})", instance->sound_cache.size());
    for (auto sound : instance->sound_cache)
    {
      ma_sound_uninit(sound.second->sound.get());
    }
    ma_engine_uninit(instance->engine.get());
    SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Terminated sound");
  }
}

float Engine::Sound::Sound::GetPosInSecs()
{
  if (!IsPlaying())
    return -1;
  if (isPaused)
    return pos;
  ma_sound_get_cursor_in_seconds(sound.get(), &pos);
  return pos;
}

bool Engine::Sound::Sound::IsPaused() const { return isPaused; }

bool Engine::Sound::Sound::IsPlaying() const
{
  return ma_sound_is_playing(sound.get());
}

void Engine::Sound::Sound::ApplyPitch(float p)
{
  ma_sound_set_pitch(sound.get(), p);
}

void Engine::Sound::Sound::ApplyVolume(float v)
{
  if (v < 0 || v > 10)
  {
    float clamped = std::clamp(v, 0.0f, 10.0f);
    SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER,
                       "Unsupported value : {}, clamping to {}", v, clamped);
    v = clamped;
  }
  ma_sound_set_volume(sound.get(), v);
}

float Engine::Sound::Sound::GetPosInFrames()
{
  if (!IsPlaying())
    return -1;
  if (isPaused)
    return posf;
  ma_sound_get_cursor_in_pcm_frames(sound.get(), &posf);
  return posf;
}
