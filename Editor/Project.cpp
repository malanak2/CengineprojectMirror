#include "Project.hpp"

#include "JsonFileBase.hpp"
#include "Util/EnumToString.hpp"
#include "Util/FileUtil.hpp"
#include "Util/LoggerUtil.hpp"
using json = nlohmann::json;

std::shared_ptr<Project> Project::New(std::string name, std::string parent_folder_path)
{
  if (!FileUtil::FolderExists(parent_folder_path))
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Folder {} does not exist", parent_folder_path);
  }

  auto p = std::make_shared<Project>();
  p->project_info = ProjectInfo{};
  p->project_info.author = "Your Name!";
  p->project_info.version = "v0.0.1";
  p->project_info.name = name;
  p->default_scene = "default_scene.json";
  return p;
}

std::shared_ptr<Project> Project::Load(std::string project_file)
{
  std::string buf;
  buf.reserve(1000);
  auto res = FileUtil::ReadFile(project_file, &buf);
  if (!res)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load project at {}", project_file);
    return nullptr;
  }
  auto p = std::make_shared<Project>();
  auto js = json(buf);
  p->FromJson(js);
  return p;
}

void Project::Use()
{
}

json Project::ToJson() const
{
  Engine::JsonFileBase base;
  base.object_type = Engine::ObjectType::Project;
  ProjectJson js;
  js.project_info = project_info;
  js.default_scene = default_scene;
  base.data = js;
  return base;
}

void Project::FromJson(json& js)
{
  Engine::JsonFileBase base = js;
  if (base.object_type != Engine::ObjectType::Project)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Tried to load json of type {} as a project",
                        Util::enum_to_string(base.object_type));
    return;
  }
  ProjectJson castjs = base.data;
  this->project_info = std::move(castjs.project_info);
  this->default_scene = std::move(castjs.default_scene);
}

void Project::Build()
{
}
