#include "ComponentRenderable.hpp"
#include "Graphics/Material.hpp"
#include "Graphics/Model.hpp"
#include "Interfaces/IComponent.hpp"
#include "JsonFileBase.hpp"
#include "Util/LoggerUtil.hpp"
#include <memory>
#include <spdlog/spdlog.h>
#include <tracy/Tracy.hpp>
#include "Scene.hpp"

#include "Object.hpp"
using namespace Engine::Graphics;

void ComponentRenderable::EarlySetup() { EnsureLoaded(); }

void ComponentRenderable::EnsureLoaded()
{
  if (loaded)
    return;
  loaded = true;
  LoadResources();
}

void ComponentRenderable::LoadResources()
{
  ZoneScoped;
  const bool wasRegistered = !registeredMaterial.expired();
  UnregisterFromMaterial();

  model = Model::Create(GetModelPath());
  material = Material::Create(GetMaterialPath());

  if (!material || !material->usable)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load material at {}",
                        GetMaterialPath());
    return;
  }
  if (wasRegistered)
    RegisterWithMaterial();
}

std::vector<bool> ComponentRenderable::GetEnabledMeshes() const
{
  if (!model)
    return {};
  const auto& mList = model->GetMeshes();
  std::vector<bool> result(mList.size(), true);
  for (size_t i = 0; i < mList.size(); ++i)
  {
    if (std::find(disabled_meshes.begin(), disabled_meshes.end(),
                  mList[i].name) != disabled_meshes.end())
    {
      result[i] = false;
    }
  }
  return result;
}

bool ComponentRenderable::IsMeshEnabled(const std::string& meshName) const
{
  return std::find(disabled_meshes.begin(), disabled_meshes.end(), meshName) ==
    disabled_meshes.end();
}

void ComponentRenderable::SetMeshEnabled(const std::string& meshName,
                                         bool enabled)
{
  auto it = std::find(disabled_meshes.begin(), disabled_meshes.end(), meshName);
  if (!enabled && it == disabled_meshes.end())
  {
    disabled_meshes.push_back(meshName);
  }
  else if (enabled && it != disabled_meshes.end())
  {
    disabled_meshes.erase(it);
  }
}

bool ComponentRenderable::IsValid()
{
  if (!material || !material->usable)
    return false;
  return !model || model->isValid;
}

json ComponentRenderable::ToJson() const
{
  JsonFileBase jb;
  RenderableDataJson j;
  j.disabled_meshes = this->disabled_meshes;
  jb.object_type = ObjectType::Component;
  jb.data = j;
  return jb;
}

void ComponentRenderable::RegisterWithMaterial()
{
  if (!material || !material->usable)
    return;
  if (!registeredMaterial.expired())
    return;
  material->renderableObjects.push_back(shared_from_this());
  registeredMaterial = material;
}

void ComponentRenderable::UnregisterFromMaterial()
{
  auto m = registeredMaterial.lock();
  registeredMaterial.reset();
  if (!m)
    return;
  std::erase_if(m->renderableObjects,
                [this](const auto& r) { return r.get() == this; });
}

void ComponentRenderable::OnEnable()
{
  EnsureLoaded();
  RegisterWithMaterial();
}

void ComponentRenderable::OnDisable() { UnregisterFromMaterial(); }

void ComponentRenderable::FromJson(json& js)
{
  JsonFileBase file_base;
  file_base = js;
  if (file_base.object_type != ObjectType::Component)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER,
                        "Tried to load a component::renderable from a json "
                        "file of different object_type.");
    return;
  }
  RenderableDataJson json_inst = js["data"];
  disabled_meshes = json_inst.disabled_meshes;
}

std::vector<Uniform> UniformBuilder::Build() { return uniforms; }
