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
    std::string GetMaterialPath() override { return material_path; }
    std::string GetModelPath() override { return model_path; }

    std::vector<Uniform> CollectUniforms() override
    {
      return UniformBuilder::Create()->Add(glm::vec4{0, 0, 0, 1})->Build();
    }

    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] std::string material_path;
    [[=Attr::Serialize{}]] [[=Attr::Editor{}]] std::string model_path;
  };
} // namespace Engine::Graphics
