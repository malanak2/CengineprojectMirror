#pragma once
#include "Graphics/Components/ComponentRenderable.hpp"
#include "ScriptSystem.hpp"
#include "Graphics/VideoPlayer.hpp"

// AI-Assisted
namespace Engine::Video
{
  //!
  //! @brief Plays resources/videos/<path> on a quad.
  //!
  class [[=Attr::Script{}]] ComponentVideoPlayer
    : public Graphics::ComponentRenderable
  {
    REGISTER_CLASS(ComponentVideoPlayer);

  public:
    std::string GetMaterialPath() override { return "materials/video.json"; }
    std::string GetModelPath() override { return "models/ico.obj"; }
    std::vector<Graphics::Uniform> CollectUniforms() override { return {}; }
    unsigned int GetTextureOverride() override { return player.Texture(); }

    void OnEnable() override;
    void OnDisable() override;
    void Update() override;
    void End() override;

    [[=Attr::Editor{}]] void Restart();
    [[=Attr::Editor{}]] void Pause();
    [[=Attr::Editor{}]] void Resume();

    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] std::string path = "";
    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] std::string group = "";
    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] bool autoplay = true;
    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] bool loop = false;
    //! Sets scale.x = scale.y * video aspect when a video loads.
    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] bool match_aspect = true;
    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] [[=Attr::Range{0.0, 1.0}]]
    float volume = 1.0f;
    [[=Attr::Editor{}]] [[=Attr::ReadOnly{}]] std::string error = "None";

    VideoPlayer player;

  private:
    void StartPlayback();
    float appliedVolume = -1.0f;
    bool userPaused = false;
  };
} // namespace Engine::Video
