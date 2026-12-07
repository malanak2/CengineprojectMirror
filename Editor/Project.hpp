#pragma once
#include <string>
#include <vector>

#include "Interfaces/IJson.hpp"

struct ProjectInfo
{
  //!
  //! @brief The project author
  //!
  std::string author;

  //!
  //! @brief The current version. Is string so you can have something like "v0.5.65f-open-beta"
  //!
  std::string version;

  //!
  //! @brief Project name
  //!
  std::string name;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ProjectInfo, author, version);

struct BuildInfoOut
{
  //!
  //! @brief The time the build process TODO: started/finished
  //!
  uint64_t build_time;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(BuildInfoOut, build_time);

struct ProjectJson
{
public:
  ProjectInfo project_info;
  std::string default_scene;
  std::string cmake_args;
  std::string compiler_args;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ProjectJson, project_info, default_scene);


class Project : public Engine::IJson, public std::enable_shared_from_this<Project>
{
public:
  //! 
  //! @brief Generates a basic buildable project with a sample scene
  //!
  //! @param name Name of the project
  //! @param parent_folder_path Where to create the project folder
  //! @return Pointer to the created project - In case of failure returns nullptr
  //!
  static std::shared_ptr<Project> New(std::string name, std::string parent_folder_path);
  static std::shared_ptr<Project> Load(std::string parent_folder_path);

  //!
  //! @brief Sets up the engine to use this project. Editor still needs to be setup separately
  //!
  void Use();

  json ToJson() const override;
  void FromJson(json& js) override;

  //!
  //! @brief Assumes scenes in resources/scenes
  //!
  std::string default_scene;

  //!
  //! @brief Contains the project info;
  //!
  ProjectInfo project_info;

  //!
  //! @brief Arguments to be passed to cmake
  //!
  std::string cmake_args;
  //!
  //! @brief Compiler arguments
  std::string compiler_args;

  //!
  //! @brief Builds the project
  //!
  void Build();

private:
  std::string path;

  Project()
  {
  }
};
