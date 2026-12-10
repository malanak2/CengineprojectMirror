#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

#include "Interfaces/IJson.hpp"

struct ProjectInfo
{
  std::string author;
  std::string version; //! String so "v0.5.65f-open-beta" works
  std::string name; //! Project name
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ProjectInfo, author, version, name);

struct BuildInfoOut
{
  uint64_t build_time = 0; //! Unix seconds when the build finished
  bool success = false;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(BuildInfoOut, build_time, success);

struct ProjectJson
{
  ProjectInfo project_info;
  std::string default_scene = "default.json";
  std::string cmake_args;
  std::string compiler_args;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ProjectJson, project_info, default_scene, cmake_args, compiler_args);

class Project : public Engine::IJson, public std::enable_shared_from_this<Project>
{
public:
  static constexpr const char* kProjectFile = "project.json";
  //! 
  //! @brief Generates a basic buildable project at parent_folder_path/name with a sample scene
  //!
  //! @param name Name of the project
  //! @param parent_folder_path Where to create the project folder
  //! @return Pointer to the created project - In case of failure returns nullptr
  //!
  static std::shared_ptr<Project> New(std::string name, std::string parent_folder_path);
  //!
  //! @brief Tries to load the project at location
  //! 
  //! @param project_file Path to a project.json
  static std::shared_ptr<Project> Load(std::string project_file);

  void Use();

  json ToJson() const override;
  void FromJson(json& js) override;
  bool Save() const;

  //! Regenerates CMake and builds. Blocking - call from a worker thread.
  //! @param[out] output Captured cmake output
  bool Build(std::string* output = nullptr);
  //! Runs cmake configure.
  bool Configure(std::string* output = nullptr);
  //! Blocking - called from a worker thread by ScriptHotReload.
  bool BuildScripts(std::string* output = nullptr);

  std::filesystem::path Root() const { return path; }
  std::filesystem::path ProjectFile() const { return path / kProjectFile; }
  std::filesystem::path ResourcesPath() const { return path / "resources"; }
  std::filesystem::path BuildPath() const { return path / "build"; }

  std::string default_scene;
  ProjectInfo project_info;
  std::string cmake_args; //! Arguments to be passed to cmake
  std::string compiler_args; //! Arguments to be passed to the compiler
  BuildInfoOut last_build;

private:
  std::filesystem::path path;
  Project() = default;
};
