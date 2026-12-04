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
namespace Engine {
namespace Graphics {
class Material;
struct RenderableDataJson {
public:
  std::string model_path;
  std::vector<std::string> disabled_meshes;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RenderableDataJson, model_path, disabled_meshes);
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
  template<typename T>
  std::shared_ptr<UniformBuilder> Add(std::shared_ptr<T> data)
  {
    Uniform uni;
    uni.offset = total_offset;
    total_offset += sizeof(T);
    uni.size = sizeof(T);
    uni.data = std::static_pointer_cast<void>(data);
    uniforms.push_back(uni);
    return shared_from_this();
  }
  
  std::vector<Uniform> Build();
};
  // No [[=Attr::Script{}]] because this is not meant to be assigned -- Override for uniform collection
class ComponentRenderable
    : public IComponent,
      public std::enable_shared_from_this<ComponentRenderable> {
  REGISTER_CLASS(ComponentRenderable);
public:
  virtual std::string GetMaterialPath() = 0;
  virtual std::string GetModelPath() = 0;
  virtual std::vector<Uniform> CollectUniforms() = 0;
  
  ComponentRenderable();
  ComponentRenderable(std::string model_path,
                      std::shared_ptr<Object> object);

  static std::shared_ptr<ComponentRenderable>
  Create(json &js, std::shared_ptr<Object> object);
  void SetObject(std::shared_ptr<Object> object);
  void FromJson(json &js) override;

  json ToJson() const override;
  void OnEnable() override;
  void OnDisable() override;

  ComponentRenderable(json &js);
  std::shared_ptr<Material> material;
  std::shared_ptr<Model> model;
  std::string _model_path;
  std::vector<std::string> disabled_meshes;

  std::vector<bool> GetEnabledMeshes() const;
  bool IsMeshEnabled(const std::string &meshName) const;
  void SetMeshEnabled(const std::string &meshName, bool enabled);
  bool IsValid() override;

private:
  void FromData(std::string model_path,
                std::vector<std::string> disabled_meshes = {});
  void RegisterWithMaterial();
  void UnregisterFromMaterial();
  std::weak_ptr<Material> registeredMaterial;
};
} // namespace Graphics
} // namespace Engine
