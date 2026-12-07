#include "VideoPlayer.hpp"
#include "Util/FileUtil.hpp"
#include "Util/LoggerUtil.hpp"
#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstring>

extern "C" {
#include "libavcodec/avcodec.h"
#include "libavformat/avformat.h"
#include "libavutil/channel_layout.h"
#include "libavutil/frame.h"
#include "libavutil/pixdesc.h"
#include "libswresample/swresample.h"
#include "libswscale/swscale.h"
}

// AI-Assisted
namespace Engine::Video
{
  namespace
  {
    constexpr size_t kMinQueuedFrames = 3; // decoded frames kept ahead
    constexpr int kMaxPacketsPerPump = 128; // cap on work per engine frame
    constexpr double kAudioTargetSec = 0.30; // audio kept buffered ahead
    constexpr double kRingSec = 2.0; // ring buffer capacity
  } // namespace

  VideoPlayer::VideoPlayer()
  {
    pkt_ = av_packet_alloc();
    frame_ = av_frame_alloc();
  }

  VideoPlayer::~VideoPlayer()
  {
    if (hookRegistered_ && Sound::SoundSystem::instance)
      Sound::SoundSystem::RemoveShutdownHook(this);
    Unload();
    ReleaseGL();
    av_frame_free(&frame_);
    av_packet_free(&pkt_);
  }

  void VideoPlayer::AllocateTexture(int w, int h)
  {
    width_ = w;
    height_ = h;
    rgba_.assign(static_cast<size_t>(w) * h * 4, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, tex_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 rgba_.data());
    glBindTexture(GL_TEXTURE_2D, 0);
  }

  void VideoPlayer::EnsureTexture()
  {
    if (tex_)
      return;
    glGenTextures(1, &tex_);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, tex_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    AllocateTexture(1, 1); // transparent until the first frame arrives
  }

  unsigned int VideoPlayer::Texture()
  {
    EnsureTexture();
    return tex_;
  }

  void VideoPlayer::ReleaseGL()
  {
    if (tex_)
    {
      glDeleteTextures(1, &tex_);
      tex_ = 0;
    }
    width_ = height_ = 0;
  }

  bool VideoPlayer::Load(const std::string& path, bool loop, bool startPaused,
                         std::shared_ptr<Sound::Group> group)
  {
    Unload();
    EnsureTexture();
    loop_ = loop;

    if (!hookRegistered_ && Sound::SoundSystem::instance)
    {
      // The audio engine dies before the GL context: release both there.
      Sound::SoundSystem::AddShutdownHook(this, [this]
      {
        Unload();
        ReleaseGL();
      });
      hookRegistered_ = true;
    }

    const std::string full = FileUtil::sanitizePath("videos/" + path);
    if (avformat_open_input(&fmt_, full.c_str(), nullptr, nullptr) < 0)
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to open video {}", full);
      Unload();
      return false;
    }
    if (avformat_find_stream_info(fmt_, nullptr) < 0)
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "No stream info in {}", full);
      Unload();
      return false;
    }

    const AVCodec* vdec = nullptr;
    vidx_ = av_find_best_stream(fmt_, AVMEDIA_TYPE_VIDEO, -1, -1, &vdec, 0);
    if (vidx_ < 0 || !vdec)
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "No video stream in {}", full);
      Unload();
      return false;
    }
    AVStream* vs = fmt_->streams[vidx_];
    vtb_ = av_q2d(vs->time_base);
    vctx_ = avcodec_alloc_context3(vdec);
    avcodec_parameters_to_context(vctx_, vs->codecpar);
    if (avcodec_open2(vctx_, vdec, nullptr) < 0)
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Cannot open video decoder");
      Unload();
      return false;
    }
    AVRational fr = av_guess_frame_rate(fmt_, vs, nullptr);
    if (fr.num > 0 && fr.den > 0)
      frameDur_ = static_cast<double>(fr.den) / fr.num;
    startSec_ = fmt_->start_time != AV_NOPTS_VALUE
                  ? static_cast<double>(fmt_->start_time) / AV_TIME_BASE
                  : 0.0;

    AllocateTexture(vctx_->width, vctx_->height);
    SetupAudio(full, group);

    // Pre-roll: fill the audio buffer and a few frames before anything plays,
    // so the first presented frame and the first audio sample line up.
    for (int i = 0; i < 8 && !eof_; ++i)
      Pump();

    loaded_ = true;
    paused_ = false;
    ended_ = false;
    clock_ = 0.0;
    lastTime_ = glfwGetTime();
    Present(); // show frame 0 immediately, even if we start paused

    if (sound_)
    {
      Sound::SoundSystem::PlaySound(sound_);
      if (startPaused)
        sound_->Pause();
    }
    paused_ = startPaused;
    return true;
  }

  void VideoPlayer::SetupAudio(const std::string& fullPath,
                               const std::shared_ptr<Sound::Group>& group)
  {
    const AVCodec* adec = nullptr;
    aidx_ = av_find_best_stream(fmt_, AVMEDIA_TYPE_AUDIO, -1, -1, &adec, 0);
    if (aidx_ < 0 || !adec || !Sound::SoundSystem::instance)
    {
      aidx_ = -1;
      return;
    }
    auto fail = [&](const char* why)
    {
      SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER,
                         "Video audio disabled for {}: {}", fullPath, why);
      sound_.reset();
      ring_.reset();
      if (swr_)
        swr_free(&swr_);
      if (actx_)
        avcodec_free_context(&actx_);
      hasAudio_ = false;
      aidx_ = -1;
    };

    AVStream* as = fmt_->streams[aidx_];
    atb_ = av_q2d(as->time_base);
    actx_ = avcodec_alloc_context3(adec);
    avcodec_parameters_to_context(actx_, as->codecpar);
    if (avcodec_open2(actx_, adec, nullptr) < 0)
      return fail("decoder");
    if (actx_->ch_layout.order == AV_CHANNEL_ORDER_UNSPEC)
      av_channel_layout_default(&actx_->ch_layout,
                                std::max(actx_->ch_layout.nb_channels, 2));

    ma_engine* eng = Sound::SoundSystem::instance->engine.get();
    rate_ = ma_engine_get_sample_rate(eng);

    AVChannelLayout out{};
    av_channel_layout_default(&out, 2);
    if (swr_alloc_set_opts2(&swr_, &out, AV_SAMPLE_FMT_FLT, rate_,
                            &actx_->ch_layout, actx_->sample_fmt,
                            actx_->sample_rate, 0, nullptr) < 0 ||
      swr_init(swr_) < 0)
      return fail("resampler");

    auto rb = std::make_shared<ma_pcm_rb>();
    if (ma_pcm_rb_init(ma_format_f32, 2,
                       static_cast<ma_uint32>(rate_ * kRingSec), nullptr,
                       nullptr, rb.get()) != MA_SUCCESS)
      return fail("ring buffer");
    ma_pcm_rb_set_sample_rate(rb.get(), rate_);

    auto* raw = new ma_sound{};
    ma_sound_group* grp = group ? group->group.get() : nullptr;
    if (ma_sound_init_from_data_source(eng, rb.get(), 0, grp, raw) !=
      MA_SUCCESS)
    {
      delete raw;
      ma_pcm_rb_uninit(rb.get());
      return fail("ma_sound");
    }
    // The deleter owns the ring buffer too, so the ring can never be freed
    // while the audio thread might still read from it.
    std::shared_ptr<ma_sound> sp(raw, [rb](ma_sound* s)
    {
      ma_sound_uninit(s);
      ma_pcm_rb_uninit(rb.get());
      delete s;
    });

    ring_ = rb;
    sound_ = std::make_shared<Sound::Sound>();
    sound_->path = fullPath;
    sound_->sound = sp;
    hasAudio_ = true;
    framesWritten_ = 0;
    audioBaseSet_ = false;
    audioBase_ = 0.0;
  }

  void VideoPlayer::Unload()
  {
    loaded_ = false;
    ended_ = false;
    eof_ = false;
    hasAudio_ = false;

    if (sound_)
    {
      sound_->Stop();
      sound_.reset(); // ma_sound_uninit + ring buffer uninit via deleter
    }
    ring_.reset();
    for (auto& q : queue_)
      av_frame_free(&q.frame);
    queue_.clear();
    if (swr_)
      swr_free(&swr_);
    if (sws_)
    {
      sws_freeContext(sws_);
      sws_ = nullptr;
    }
    if (actx_)
      avcodec_free_context(&actx_);
    if (vctx_)
      avcodec_free_context(&vctx_);
    if (fmt_)
      avformat_close_input(&fmt_);

    framesWritten_ = 0;
    audioBase_ = 0.0;
    audioBaseSet_ = false;
    loopOffset_ = 0.0;
    videoEndRel_ = 0.0;
    clock_ = 0.0;
    vidx_ = aidx_ = -1;
  }

  bool VideoPlayer::Update()
  {
    if (!loaded_ || ended_)
      return false;
    const double now = glfwGetTime();
    const double dt = now - lastTime_;
    lastTime_ = now;
    if (paused_)
      return true;
    if (!hasAudio_)
      clock_ += dt;

    Pump();
    Present();

    if (eof_ && queue_.empty() && (!hasAudio_ || AudioBuffered() == 0))
    {
      ended_ = true;
      if (sound_)
        sound_->Stop();
      return false;
    }
    return true;
  }

  void VideoPlayer::Pause()
  {
    if (!loaded_ || paused_)
      return;
    paused_ = true;
    if (sound_)
      sound_->Pause();
  }

  void VideoPlayer::Resume()
  {
    if (!loaded_ || !paused_)
      return;
    paused_ = false;
    lastTime_ = glfwGetTime(); // don't count the paused time
    if (sound_)
      sound_->Resume();
  }

  uint32_t VideoPlayer::AudioBuffered() const
  {
    return ring_ ? ma_pcm_rb_available_read(ring_.get()) : 0;
  }

  // Audio position = frames the audio thread has actually consumed. This does
  // not depend on ma_sound cursors (a ring buffer has none), and it freezes by
  // itself on pause, underrun or pitch changes.
  double VideoPlayer::Clock() const
  {
    if (hasAudio_ && ring_)
    {
      const uint64_t consumed = framesWritten_ - AudioBuffered();
      return audioBase_ + static_cast<double>(consumed) / rate_;
    }
    return clock_;
  }

  double VideoPlayer::Time() const { return Clock(); }

  void VideoPlayer::Pump()
  {
    for (int i = 0; i < kMaxPacketsPerPump && !eof_; ++i)
    {
      const bool needVideo = queue_.size() < kMinQueuedFrames;
      const bool needAudio =
        hasAudio_ && AudioBuffered() < kAudioTargetSec * rate_;
      if (!needVideo && !needAudio)
        break;
      ReadPacket();
    }
  }

  void VideoPlayer::ReadPacket()
  {
    if (av_read_frame(fmt_, pkt_) < 0)
    {
      // End of file: flush both decoders so the last frames are not lost.
      avcodec_send_packet(vctx_, nullptr);
      DrainVideo();
      if (hasAudio_)
      {
        avcodec_send_packet(actx_, nullptr);
        DrainAudio(false);
        DrainAudio(true); // flush the resampler
      }
      if (!(loop_ && Loop()))
        eof_ = true;
      return;
    }
    if (pkt_->stream_index == vidx_)
    {
      if (avcodec_send_packet(vctx_, pkt_) >= 0)
        DrainVideo();
    }
    else if (hasAudio_ && pkt_->stream_index == aidx_)
    {
      if (avcodec_send_packet(actx_, pkt_) >= 0)
        DrainAudio(false);
    }
    av_packet_unref(pkt_);
  }

  void VideoPlayer::DrainVideo()
  {
    while (avcodec_receive_frame(vctx_, frame_) == 0)
    {
      const int64_t ts = frame_->best_effort_timestamp;
      const double rel =
        ts != AV_NOPTS_VALUE ? ts * vtb_ - startSec_ : videoEndRel_;
      const double dur =
        frame_->duration > 0 ? frame_->duration * vtb_ : frameDur_;
      videoEndRel_ = rel + dur;

      AVFrame* f = av_frame_alloc();
      av_frame_move_ref(f, frame_);
      queue_.push_back({f, rel + loopOffset_});
    }
  }

  void VideoPlayer::DrainAudio(bool flush)
  {
    if (flush)
    {
      const int cap = swr_get_out_samples(swr_, 0);
      if (cap <= 0)
        return;
      audioTmp_.resize(static_cast<size_t>(cap) * 2);
      uint8_t* out[1] = {reinterpret_cast<uint8_t*>(audioTmp_.data())};
      const int n = swr_convert(swr_, out, cap, nullptr, 0);
      if (n > 0)
        WriteAudio(audioTmp_.data(), n);
      return;
    }
    while (avcodec_receive_frame(actx_, frame_) == 0)
    {
      if (!audioBaseSet_)
      {
        audioBaseSet_ = true;
        const int64_t ts = frame_->best_effort_timestamp;
        audioBase_ = ts != AV_NOPTS_VALUE ? ts * atb_ - startSec_ : 0.0;
      }
      const int cap = swr_get_out_samples(swr_, frame_->nb_samples);
      if (cap > 0)
      {
        audioTmp_.resize(static_cast<size_t>(cap) * 2);
        uint8_t* out[1] = {reinterpret_cast<uint8_t*>(audioTmp_.data())};
        const int n = swr_convert(
          swr_, out, cap, const_cast<const uint8_t**>(frame_->extended_data),
          frame_->nb_samples);
        if (n > 0)
          WriteAudio(audioTmp_.data(), n);
      }
      av_frame_unref(frame_);
    }
  }

  void VideoPlayer::WriteAudio(const float* src, int frames)
  {
    while (frames > 0)
    {
      ma_uint32 chunk = static_cast<ma_uint32>(frames);
      void* dst = nullptr;
      if (ma_pcm_rb_acquire_write(ring_.get(), &chunk, &dst) != MA_SUCCESS ||
        chunk == 0)
      {
        SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER,
                           "Video audio ring full, dropping {} frames", frames);
        return;
      }
      std::memcpy(dst, src, static_cast<size_t>(chunk) * 2 * sizeof(float));
      ma_pcm_rb_commit_write(ring_.get(), chunk);
      framesWritten_ += chunk;
      src += static_cast<size_t>(chunk) * 2;
      frames -= static_cast<int>(chunk);
    }
  }

  // Gapless loop: seek the demuxer back, keep the audio timeline running, and
  // shift video timestamps by the audio length written so far. The ring buffer
  // is never reset (that is not safe while the audio thread reads from it).
  bool VideoPlayer::Loop()
  {
    const int64_t ts = fmt_->start_time != AV_NOPTS_VALUE ? fmt_->start_time : 0;
    if (av_seek_frame(fmt_, -1, ts, AVSEEK_FLAG_BACKWARD) < 0)
      return false;
    avcodec_flush_buffers(vctx_);
    if (actx_)
      avcodec_flush_buffers(actx_);
    loopOffset_ = hasAudio_
                    ? static_cast<double>(framesWritten_) / rate_
                    : loopOffset_ + videoEndRel_;
    videoEndRel_ = 0.0;
    return true;
  }

  void VideoPlayer::Present()
  {
    const double t = Clock();
    AVFrame* latest = nullptr;
    // Show the newest frame that is due; older due frames are dropped, which is
    // how we catch up after a hitch instead of playing in slow motion.
    while (!queue_.empty() && queue_.front().pts <= t)
    {
      if (latest)
        av_frame_free(&latest);
      latest = queue_.front().frame;
      queue_.pop_front();
    }
    if (latest)
    {
      Upload(latest);
      av_frame_free(&latest);
    }
  }

  void VideoPlayer::Upload(AVFrame* f)
  {
    const int w = f->width, h = f->height;
    if (w <= 0 || h <= 0)
      return;
    if (w != width_ || h != height_)
      AllocateTexture(w, h);

    sws_ = sws_getCachedContext(sws_, w, h, static_cast<AVPixelFormat>(f->format),
                                w, h, AV_PIX_FMT_RGBA, SWS_BILINEAR, nullptr,
                                nullptr, nullptr);
    if (!sws_)
      return;
    // HD content is BT.709, swscale defaults to BT.601: tell it.
    const int* srcCoef = sws_getCoefficients(
      f->colorspace == AVCOL_SPC_BT709 ? SWS_CS_ITU709 : SWS_CS_DEFAULT);
    sws_setColorspaceDetails(sws_, srcCoef, f->color_range == AVCOL_RANGE_JPEG,
                             sws_getCoefficients(SWS_CS_DEFAULT), 1, 0, 1 << 16,
                             1 << 16);

    // Write the image bottom-up (negative stride): the engine's textures use
    // GL's bottom-left origin (stb flips on load), so a standard quad works.
    uint8_t* dst[4] = {
      rgba_.data() + static_cast<size_t>(h - 1) * w * 4,
      nullptr, nullptr, nullptr
    };
    int dstStride[4] = {-w * 4, 0, 0, 0};
    sws_scale(sws_, f->data, f->linesize, 0, h, dst, dstStride);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, tex_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE,
                    rgba_.data());
    glBindTexture(GL_TEXTURE_2D, 0);
  }
} // namespace Engine::Video
