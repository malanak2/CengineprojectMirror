#pragma once
#include "Graphics/Components/ComponentRenderable.hpp"
#include "ScriptSystem.hpp"

namespace Editor {
  class [[=Engine::Attr::Script{}]] AnimTestRenderer : public Engine::Graphics::ComponentRenderable {
    REGISTER_CLASS(AnimTestRenderer);
  public:
    std::string GetMaterialPath() override { return "materials/anim_model.json"; }
    std::string GetModelPath() override { return "models/animtest/scene.gltf"; }
    std::vector<Engine::Graphics::Uniform> CollectUniforms() override { return {}; }
  };
} // namespace Engine::Graphics
