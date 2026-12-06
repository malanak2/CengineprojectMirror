#pragma once

#include "Graphics/Model.hpp"
#include "Interfaces/IComponent.hpp"
#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <memory>
#include <string>

#include "ScriptSystem.hpp"
#include "Graphics/Program.hpp"

using json = nlohmann::json;

namespace Engine
{
  namespace Graphics
  {
    class Material;

    struct RenderableDataJson
    {
    public:
      std::vector<std::string> disabled_meshes;
    };

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(RenderableDataJson, disabled_meshes);

    struct Uniform
    {
      int offset;
      size_t size;
      std::shared_ptr<void> data;
    };

    class UniformBuilder : public std::enable_shared_from_this<UniformBuilder>
    {
    public:
      std::vector<Uniform> uniforms = {};
      size_t total_offset = 0;

      static std::shared_ptr<UniformBuilder> Create()
      {
        return std::make_shared<UniformBuilder>();
      }

      static constexpr size_t Align(size_t size)
      {
        return size >= 12 ? 16 : (size >= 8 ? 8 : 4);
      }

      template <typename T>
      std::shared_ptr<UniformBuilder> Add(const T& value)
      {
        static_assert(std::is_trivially_copyable_v<T>);
        const size_t a = Align(sizeof(T));
        total_offset = (total_offset + a - 1) / a * a;
        Uniform uni;
        uni.offset = static_cast<int>(total_offset);
        uni.size = sizeof(T);
        uni.data = std::make_shared<T>(value);
        total_offset += sizeof(T);
        uniforms.push_back(std::move(uni));
        return shared_from_this();
      }

      std::vector<Uniform> Build();
    };

    // No [[=Attr::Script{}]] because this is not meant to be assigned -- Override for uniform collection
    class ComponentRenderable
      : public IComponent,
        public std::enable_shared_from_this<ComponentRenderable>
    {
      REGISTER_CLASS(ComponentRenderable);

    public:
      virtual std::string GetMaterialPath() = 0;
      virtual std::string GetModelPath() = 0;
      virtual std::vector<Uniform> CollectUniforms() = 0;

      //! GL texture to bind instead of the material's texture (0 = none).
      virtual unsigned int GetTextureOverride() { return 0; }

      void EarlySetup() override;
      void OnEnable() override;
      void OnDisable() override;
      void FromJson(json& js) override;
      json ToJson() const override;
      bool IsValid() override;

      void EnsureLoaded();

      std::shared_ptr<Material> material;
      std::shared_ptr<Model> model;
      std::vector<std::string> disabled_meshes;

      std::vector<bool> GetEnabledMeshes() const;
      bool IsMeshEnabled(const std::string& meshName) const;
      void SetMeshEnabled(const std::string& meshName, bool enabled);

    private:
      void LoadResources();
      void RegisterWithMaterial();
      void UnregisterFromMaterial();
      bool loaded = false;
      std::weak_ptr<Material> registeredMaterial;
    };
  } // namespace Graphics
} // namespace Engine
