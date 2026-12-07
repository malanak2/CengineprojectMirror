#pragma once
#include "Graphics/Components/ComponentRenderable.hpp"
#include "ScriptSystem.hpp"
#include "Util/GlmJson.hpp"
#include <glm/glm.hpp>

namespace Editor
{
  class [[=Engine::Attr::Script{}]] MagicianRenderer : public Engine::Graphics::ComponentRenderable
  {
    REGISTER_CLASS(MagicianRenderer);

  public:
    std::string GetMaterialPath() override { return "materials/basic.json"; }
    std::string GetModelPath() override { return "models/monkey_magician.obj"; }

    std::vector<Engine::Graphics::Uniform> CollectUniforms() override
    {
      return Engine::Graphics::UniformBuilder::Create()->Add(color)->Build();
    }

    [[=Engine::Attr::Serialize{}]] [[=Engine::Attr::Editor{}]]
    glm::vec4 color{0.06f, 1.0f, 0.0f, 1.0f};
  };
} // namespace Engine::Graphics
