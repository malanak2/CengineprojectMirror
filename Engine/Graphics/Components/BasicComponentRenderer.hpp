#pragma once
#include "Graphics/Components/ComponentRenderable.hpp"
#include "ScriptSystem.hpp"
#include "Util/GlmJson.hpp"
#include <glm/glm.hpp>

namespace Engine::Graphics
{
  class [[=Attr::Script{}]] BasicComponentRenderer : public ComponentRenderable
  {
    REGISTER_CLASS(BasicComponentRenderer);

  public:
    std::string GetMaterialPath() override { return "materials/basic.json"; }
    std::string GetModelPath() override { return "models/cube.obj"; }

    std::vector<Uniform> CollectUniforms() override
    {
      return UniformBuilder::Create()->Add(color)->Build();
    }

    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] glm::vec4 color{1, 1, 1, 1};
  };
} // namespace Engine::Graphics
