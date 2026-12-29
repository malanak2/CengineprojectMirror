#include "ComponentTextRenderer.hpp"

#include "Graphics/Graphics.hpp"

namespace Engine::Graphics {
void ComponentTextRenderer::Setup() {
  if (text.empty()) {return;}
  texture = TextTextureProvider::GetTextTexture(text);
}
unsigned int ComponentTextRenderer::GetTextureOverride() {
  if (texture == nullptr) {
    return Engine::Graphics::Main::FallbackTexture->texture;
  }
  return texture->GetTextureID();
}
}; // namespace Engine::Graphics