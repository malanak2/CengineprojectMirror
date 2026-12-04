#pragma once
#include "Graphics/Components/ComponentRenderable.hpp"
#include "ScriptSystem.hpp"

namespace Editor {
  class [[=Engine::Attr::Script{}]] BackpackRenderer : public Engine::Graphics::ComponentRenderable {
    REGISTER_CLASS(BackpackRenderer);
  public:
    std::string GetMaterialPath() override { return "materials/backpack.json"; }
    std::string GetModelPath() override { return "models/backpack/backpack.fbx"; }
    std::vector<Engine::Graphics::Uniform> CollectUniforms() override { return {}; }
  };
} // namespace Engine::Graphics