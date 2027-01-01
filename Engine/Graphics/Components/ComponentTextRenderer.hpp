#pragma once
#include "ComponentRenderable.hpp"
#include "ScriptSystem.hpp"
#include "Graphics/TextTextureProvider.hpp"
namespace Engine::Graphics {

class [[=Attr::Script{}]] ComponentTextRenderer : public ComponentRenderable {
  REGISTER_CLASS(ComponentTextRenderer);
public:
  std::string GetMaterialPath() override {return "materials/text.json"; }
  std::string GetModelPath() override {return "models/quad.obj"; }
  std::vector<Uniform> CollectUniforms() override {return UniformBuilder::Create()->Add(color)->Build(); }

  void Setup() override;

  unsigned int GetTextureOverride() override;
  [[=Attr::Editor{}]][[=Attr::Serialize{}]] std::string text = "";
  [[=Attr::Editor{}]]
  void UpdateTexture() {
    if (texture == nullptr) {
      texture = TextTextureProvider::GetTextTexture(text);
      return;
    }
    texture->UpdateText(text);
  }
  [[=Attr::Editor{}]][[=Attr::Serialize{}]] bool autoRescale = true;
  [[=Attr::Editor{}]][[=Attr::Serialize{}]] double scale = 1.0;


  [[=Attr::Editor{}]]
  void Rescale() {
    if (!autoRescale) return;
    auto obj = object.lock();
    float* lesser = texture->GetWidth() > texture->GetHeight() ? &obj->scale.y : &obj->scale.x;
    float* higher = texture->GetWidth() > texture->GetHeight() ? &obj->scale.x : &obj->scale.y;
    float idk = texture->GetWidth() > texture->GetHeight() ? texture->GetWidth() / texture->GetHeight() : texture->GetHeight() / texture->GetWidth();
    *lesser = scale;
    *higher = idk * scale;
  }
  [[=Attr::Editor{}]]
  int color = 0x000000;
private:
  std::shared_ptr<TextTexture> texture = nullptr;
};
COMPONENT_EXPORT_FUNCTIONS(ComponentTextRenderer.hpp);
} // namespace: Engine::Graphics