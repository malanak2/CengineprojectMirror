#pragma once

#include "Sound/SoundSystem.hpp"
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

// AI-Assisted

struct AVFormatContext;
struct AVCodecContext;
struct AVPacket;
struct AVFrame;
struct SwsContext;
struct SwrContext;

namespace Engine::Video
{
  //!
  //! @brief Decodes a video file (with or without audio) into a GL texture.
  //! Audio goes through Engine::Sound, and is also the master clock for video.
  //! All calls must come from the main thread (the one owning the GL context).
  //!
  class VideoPlayer
  {
  public:
    VideoPlayer();
    ~VideoPlayer();
    VideoPlayer(const VideoPlayer&) = delete;
    VideoPlayer& operator=(const VideoPlayer&) = delete;

    //! @param path Relative to resources/videos/
    bool Load(const std::string& path, bool loop = false,
              bool startPaused = false,
              std::shared_ptr<Sound::Group> group = nullptr);
    void Unload();

    //! Call once per frame. Returns false when nothing is playing any more.
    bool Update();

    void Pause();
    void Resume();
    void SetLoop(bool loop) { loop_ = loop; }

    bool IsLoaded() const { return loaded_; }
    bool IsPaused() const { return paused_; }
    bool HasEnded() const { return ended_; }

    //! GL texture id. Stable for the lifetime of the player (also across
    //! Load() calls); transparent until the first frame is decoded.
    unsigned int Texture();
    int Width() const { return width_; }
    int Height() const { return height_; }
    double Time() const;
    std::shared_ptr<Sound::Sound> GetSound() const { return sound_; }

  private:
    struct QueuedFrame
    {
      AVFrame* frame;
      double pts; // seconds on the playback timeline
    };

    void SetupAudio(const std::string& fullPath,
                    const std::shared_ptr<Sound::Group>& group);
    void EnsureTexture();
    void AllocateTexture(int w, int h);
    void ReleaseGL();

    void Pump();
    void ReadPacket();
    void DrainVideo();
    void DrainAudio(bool flush);
    void WriteAudio(const float* interleaved, int frames);
    bool Loop();
    void Present();
    void Upload(AVFrame* f);
    double Clock() const;
    uint32_t AudioBuffered() const;

    AVFormatContext* fmt_ = nullptr;
    AVCodecContext* vctx_ = nullptr;
    AVCodecContext* actx_ = nullptr;
    SwsContext* sws_ = nullptr;
    SwrContext* swr_ = nullptr;
    AVPacket* pkt_ = nullptr;
    AVFrame* frame_ = nullptr;

    std::deque<QueuedFrame> queue_;
    std::vector<uint8_t> rgba_;
    std::vector<float> audioTmp_;

    std::shared_ptr<ma_pcm_rb> ring_;
    std::shared_ptr<Sound::Sound> sound_;
    bool hasAudio_ = false;
    uint32_t rate_ = 48000;
    uint64_t framesWritten_ = 0;
    double audioBase_ = 0.0;
    bool audioBaseSet_ = false;

    unsigned int tex_ = 0;
    int width_ = 0, height_ = 0;
    int vidx_ = -1, aidx_ = -1;
    double vtb_ = 0.0, atb_ = 0.0;
    double startSec_ = 0.0;
    double frameDur_ = 1.0 / 30.0;
    double videoEndRel_ = 0.0;
    double loopOffset_ = 0.0;

    double clock_ = 0.0; // used only when there is no audio
    double lastTime_ = 0.0; // glfw time of the previous Update()

    bool loaded_ = false, paused_ = false, ended_ = false;
    bool eof_ = false, loop_ = false;
    bool hookRegistered_ = false;
  };
} // namespace Engine::Video
