#include "Project.hpp"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <regex>

#include "Graphics/Components/BasicComponentRenderer.hpp"
#include "Graphics/Components/CameraComponent.hpp"
#include "JsonFileBase.hpp"
#include "Scene.hpp"
#include "ScriptSystem.hpp"
#include "Util/EnumToString.hpp"
#include "Util/FileUtil.hpp"
#include "Util/LoggerUtil.hpp"

namespace fs = std::filesystem;

// Set from the editor's CMakeLists:
//   target_compile_definitions(cengineeditor PRIVATE
//     CENGINE_ROOT_DIR="${CMAKE_SOURCE_DIR}" CENGINE_CXX_COMPILER="${CMAKE_CXX_COMPILER}")
#ifndef CENGINE_ROOT_DIR
#define CENGINE_ROOT_DIR "."
#endif
#ifndef CENGINE_CXX_COMPILER
#define CENGINE_CXX_COMPILER ""
#endif

namespace
{
  bool WriteText(const fs::path& p, const std::string& text)
  {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << text;
    return static_cast<bool>(f);
  }

  std::string Replace(std::string s, const std::string& key, const std::string& val)
  {
    for (size_t pos = 0; (pos = s.find(key, pos)) != std::string::npos; pos += val.size())
      s.replace(pos, key.size(), val);
    return s;
  }

  std::string Fwd(const fs::path& p) { return p.generic_string(); } // CMake wants '/'

  std::string Quote(const std::string& s) { return "\"" + s + "\""; }

  int Run(const std::string& cmd, std::string* out)
  {
#ifdef _WIN32
    FILE* pipe = _popen((cmd + " 2>&1").c_str(), "r");
#else
    FILE* pipe = popen((cmd + " 2>&1").c_str(), "r");
#endif
    if (!pipe) return -1;
    char buf[512];
    while (fgets(buf, sizeof buf, pipe))
      if (out) out->append(buf);
#ifdef _WIN32
    return _pclose(pipe);
#else
    return pclose(pipe);
#endif
  }

  //! Adds a component by serializing-only: it is created and attached, but its lifecycle
  //! (EarlySetup/Setup/OnEnable) is NOT run, so nothing gets loaded or registered with the renderer.
  template <typename T>
  std::shared_ptr<T> AddComponentRaw(const std::shared_ptr<Engine::Object>& obj)
  {
    auto c = Engine::Main::ScriptSystem::instance->Create<T>();
    if (!c)
    {
      SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Component {} is not registered", std::string(T::GetNameS()));
      return nullptr;
    }
    c->SetObject(obj);
    obj->_components[std::string(T::GetNameS())] = c;
    return c;
  }

  //! Creates an object in the scene hierarchy without running any setup
  std::shared_ptr<Engine::Object> AddSceneObject(const std::shared_ptr<Engine::Scene>& scene,
                                                 const std::string& name, glm::vec3 position)
  {
    auto obj = std::make_shared<Engine::Object>(scene);
    auto so = std::make_shared<Engine::SceneObject>();
    so->_name = name;
    so->SetParent(scene); // appends to scene->Children
    so->scene = scene;
    so->instance = obj;
    obj->scene = scene;
    obj->sceneobject = so;
    obj->SetPosition(position);
    return obj;
  }

  bool CreateSampleScene(const fs::path& root, const std::string& sceneFile)
  {
    struct RootGuard
    {
      std::string old;
      explicit RootGuard(std::string now) : old(FileUtil::project_path) { FileUtil::project_path = std::move(now); }
      ~RootGuard() { FileUtil::project_path = old; }
    } guard(root.generic_string());

    auto scene = Engine::Scene::Create();
    scene->_name = fs::path(sceneFile).stem().string();
    scene->path = "scenes/" + sceneFile;
    scene->default_camera = "Camera";

    auto camObj = AddSceneObject(scene, "Camera", {0.0f, 1.5f, 5.0f});
    auto cam = AddComponentRaw<Engine::Graphics::CameraComponent>(camObj);
    if (!cam) return false;
    cam->fov = 45.0f;
    cam->near = 0.1f;
    cam->far = 2500.0f;

    auto cubeObj = AddSceneObject(scene, "Cube", {0.0f, 0.0f, 0.0f});
    auto renderer = AddComponentRaw<Engine::Graphics::BasicComponentRenderer>(cubeObj);
    if (!renderer) return false;
    renderer->material_path = "materials/basic.json";
    renderer->model_path = "models/cube.obj";
    auto saveScene = [=](std::shared_ptr<Engine::Scene> scene)
    {
      if (scene->loadFailed)
        return true;
      if (scene->path.empty())
      {
        SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Can't save a scene with no path");
        return false;
      }
      bool ok = true;
      std::function<void(const std::shared_ptr<Engine::SceneObject>&)> saveNested =
        [&](const std::shared_ptr<Engine::SceneObject>& so)
      {
        for (const auto& c : so->Children)
        {
          if (auto s = std::dynamic_pointer_cast<Engine::Scene>(c))
            ok = s->Save() && ok;
          else
            saveNested(c);
        }
      };
      saveNested(scene->shared_from_this());
      SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Saving scene to {}...",
                         (root / "resources/" /scene->path).generic_string());
      std::string str = json(scene->FileToJson()).dump(2);
      if (!WriteText(root / "resources/" / scene->path, str))
      {
        SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to save scene to {}",
                            (root / "resources/" / scene->path).generic_string());
        ok = false;
      }
      return ok;
    };
    return saveScene(scene);
  }

  const char* kCMakeTemplate = R"CMK(cmake_minimum_required(VERSION 3.28)
project(@NAME@ LANGUAGES C CXX)

set(CENGINE_ROOT "@ENGINE_ROOT@" CACHE PATH "cengine source root")
# Set by the editor so plugins are built with the same defines as the editor/engine
set(DEBUG false CACHE STRING "Include debug code")

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if (UNIX AND NOT APPLE)
  set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
  set(CMAKE_INSTALL_RPATH "$ORIGIN")
endif ()
if (DEBUG)
  add_compile_definitions(DEBUG=1)
endif ()

add_subdirectory(${CENGINE_ROOT}/Engine ${CMAKE_BINARY_DIR}/cengine)

# ---- Game executable (scripts are linked in statically; COMPONENT_EXPORT_FUNCTIONS is a no-op here) ----
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)

add_executable(@NAME@ main.cpp ${GAME_SOURCES})
target_include_directories(@NAME@ PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(@NAME@ PRIVATE cengine)

add_custom_command(TARGET @NAME@ POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources $<TARGET_FILE_DIR:@NAME@>/resources
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/Engine.ini $<TARGET_FILE_DIR:@NAME@>/Engine.ini)

# ---- Hot-reload modules: one per .cpp in src/scripts -> build/hotreload/<same subfolders>/<name>.so ----
set(HOTRELOAD_DIR ${CMAKE_BINARY_DIR}/hotreload)
set(SCRIPTS_ROOT ${CMAKE_SOURCE_DIR}/src/scripts)
file(GLOB_RECURSE SCRIPT_SOURCES RELATIVE ${SCRIPTS_ROOT} CONFIGURE_DEPENDS ${SCRIPTS_ROOT}/*.cpp)
add_custom_target(scripts)

foreach (rel_src IN LISTS SCRIPT_SOURCES)
  string(REGEX REPLACE "\\.cpp$" "" rel_noext ${rel_src})
  get_filename_component(script_name ${rel_noext} NAME)
  get_filename_component(rel_dir ${rel_noext} DIRECTORY)
  string(MAKE_C_IDENTIFIER "script_${rel_noext}" target)

  add_library(${target} MODULE ${SCRIPTS_ROOT}/${rel_src})
  target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/src ${SCRIPTS_ROOT})
  # cengine is SHARED: the module binds to the editor's single ScriptSystem::instance
  target_link_libraries(${target} PRIVATE cengine)
  target_compile_definitions(${target} PRIVATE CENGINE_HOTRELOAD_MODULE)

  if (rel_dir)
    set(out_dir ${HOTRELOAD_DIR}/${rel_dir})
  else ()
    set(out_dir ${HOTRELOAD_DIR})
  endif ()
  set_target_properties(${target} PROPERTIES
    OUTPUT_NAME ${script_name}
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "$<1:${out_dir}>"
    RUNTIME_OUTPUT_DIRECTORY "$<1:${out_dir}>"
    BUILD_WITH_INSTALL_RPATH ON
    INSTALL_RPATH "$ORIGIN")

  if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # Otherwise template statics get STB_GNU_UNIQUE and dlclose never really unloads
    target_compile_options(${target} PRIVATE -fno-gnu-unique)
  endif ()
  add_dependencies(scripts ${target})
endforeach ()
)CMK";

  const char* kMainTemplate = R"(// Generated by cengine.
#include <filesystem>
#include <iostream>

#include "Engine.hpp"
#include "ScriptSystem.hpp"
#include "Util/FileUtil.hpp"

int main(int argc, char** argv)
{
  // Resources and Engine.ini live next to the executable
  auto root = std::filesystem::weakly_canonical(std::filesystem::path(argv[0])).parent_path();
  FileUtil::project_path = root.generic_string();

  Engine::Main::RegisterEngineScripts();
  // TODO: register your own components here (ScriptSystem::instance->scan_scope<...>())

  Engine::Engine::Init((root / "Engine.ini").generic_string());
  Engine::Engine::LoadScene();
  Engine::Engine::instance->Run();
  return 0;
}
)";

  std::mutex& BuildMutex()
  {
    static std::mutex m;
    return m;
  }
std::string PkgEnvPrefix()
  {
    const std::string dir = CENGINE_VCPKG_PKGCONFIG;
    if (dir.empty() || dir.starts_with("/")) return "";
#ifdef _WIN32
    const char sep = ';';
#else
    const char sep = ':';
#endif
    std::string value = dir;
    if (const char* cur = std::getenv("PKG_CONFIG_PATH"); cur && *cur)
      value += sep + std::string(cur);
    return "cmake -E env " + Quote("PKG_CONFIG_PATH=" + value) + " ";
  }
} // namespace

std::shared_ptr<Project> Project::New(std::string name, std::string parent_folder_path)
{
  auto log = ENGINE_UTIL_LOGGER;
  std::error_code ec;

  // Valid name
  if (!std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_-]*")))
  {
    SPDLOG_LOGGER_ERROR(log, "Invalid project name '{}' (use letters, digits, '_' and '-')", name);
    return nullptr;
  }
  fs::path parent(parent_folder_path);
  if (!fs::exists(parent, ec) || !fs::is_directory(parent, ec))
  {
    SPDLOG_LOGGER_ERROR(log, "Parent '{}' does not exist or is not a folder", parent_folder_path);
    return nullptr;
  }
  fs::path root = fs::absolute(parent / name, ec);
  if (fs::exists(fs::symlink_status(root, ec)))
  {
    SPDLOG_LOGGER_ERROR(log, "'{}' already exists", root.string());
    return nullptr;
  }

  auto fail = [&](const char* what) -> std::shared_ptr<Project>
  {
    SPDLOG_LOGGER_ERROR(log, "Project creation failed: {}", what);
    fs::remove_all(root, ec);
    return nullptr;
  };

  if (!fs::create_directory(root, ec)) return fail("could not create project folder");

  auto p = std::shared_ptr<Project>(new Project());
  p->path = root;
  p->project_info = {"Your Name!", "v0.0.1", name};
  p->default_scene = "default.json";

  const fs::path engineRes = fs::path(CENGINE_ROOT_DIR) / "resources";
  fs::create_directories(p->ResourcesPath() / "scenes", ec);
  for (const char* sub : {"materials", "shader", "generated", "textures", "models", "prefabs", "sounds"})
  {
    fs::create_directories(p->ResourcesPath() / sub, ec);
  }
  for (const char* sub : {"materials", "shader", "generated", "textures/metadata"})
  {
    if (fs::exists(engineRes / sub, ec))
      fs::copy(engineRes / sub, p->ResourcesPath() / sub,
               fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    else
      SPDLOG_LOGGER_WARN(log, "Engine resource folder {} missing - build may not run", (engineRes / sub).string());
  }
  for (const char* file : {"models/cube.obj", "inputmap.json", "textures/fallback.png"})
  {
    if (fs::exists(engineRes / file, ec))
      fs::copy_file(engineRes / file, p->ResourcesPath() / file, fs::copy_options::overwrite_existing, ec);
  }

  if (!p->Save()) return fail("could not write project.json");
  if (!CreateSampleScene(root, p->default_scene))
    return fail("could not create sample scene");
  std::string ini = "[Window]\nTitle=" + name + "\n[Graphics]\nEnableAntiAliasing=true\nEnableVsync=true\n"
    "MaterialPath=materials\nTexturePath=textures/metadata\nScenePath=scenes\nRenderBoundingBoxes=false\n"
    "[Defaults]\nStartupScenePath=scenes/" + p->default_scene + "\nInputPath=inputmap.json\n";
  if (!WriteText(root / "Engine.ini", ini)) return fail("could not write Engine.ini");
  if (!WriteText(root / "main.cpp", kMainTemplate)) return fail("could not write main.cpp");
  fs::create_directories(root / "src", ec);
  std::string cmake = Replace(Replace(kCMakeTemplate, "@NAME@", name), "@ENGINE_ROOT@", Fwd(CENGINE_ROOT_DIR));
  if (!WriteText(root / "CMakeLists.txt", cmake)) return fail("could not write CMakeLists.txt");

  SPDLOG_LOGGER_INFO(log, "Created project {} at {}", name, root.string());
  return p;
}

std::shared_ptr<Project> Project::Load(std::string project_file)
{
  std::string buf;
  if (FileUtil::ReadFileAbsolute(project_file, &buf) != 0)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Failed to load project at {}", project_file);
    return nullptr;
  }
  auto p = std::shared_ptr<Project>(new Project());
  p->path = fs::absolute(fs::path(project_file)).parent_path();
  try
  {
    auto js = json::parse(buf);
    p->FromJson(js);
  }
  catch (const std::exception& e)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "Invalid project file {}: {}", project_file, e.what());
    return nullptr;
  }
  return p;
}

void Project::Use()
{
  FileUtil::project_path = path.generic_string();
}

json Project::ToJson() const
{
  Engine::JsonFileBase base;
  base.object_type = Engine::ObjectType::Project;
  ProjectJson js;
  js.project_info = project_info;
  js.default_scene = default_scene;
  js.cmake_args = cmake_args;
  js.compiler_args = compiler_args;
  base.data = js;
  return base;
}

void Project::FromJson(json& js)
{
  Engine::JsonFileBase base = js;
  if (base.object_type != Engine::ObjectType::Project)
    throw std::runtime_error("json is not a project");
  ProjectJson c = base.data;
  project_info = std::move(c.project_info);
  default_scene = std::move(c.default_scene);
  cmake_args = std::move(c.cmake_args);
  compiler_args = std::move(c.compiler_args);
}

bool Project::Save() const
{
  return WriteText(ProjectFile(), ToJson().dump(2));
}
bool Project::Configure(std::string* output)
{
  std::string local;
  std::string& out = output ? *output : local;
  const std::string generator = CENGINE_CMAKE_GENERATOR;

  {
    std::error_code ec;
    auto cache = BuildPath() / "CMakeCache.txt";
    if (fs::exists(cache, ec) && !generator.empty())
    {
      std::ifstream in(cache);
      std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
      if (text.find("CMAKE_GENERATOR:INTERNAL=" + generator) == std::string::npos)
      {
        SPDLOG_LOGGER_WARN(ENGINE_UTIL_LOGGER, "Generator changed - wiping {}", BuildPath().generic_string());
        fs::remove_all(BuildPath(), ec);
      }
    }
  }
  std::string cfg = PkgEnvPrefix() + "cmake -S " + Quote(Fwd(path)) + " -B " + Quote(Fwd(BuildPath())) +
      " -DCMAKE_BUILD_TYPE=Release";
  if (std::string tc = CENGINE_TOOLCHAIN_FILE; !tc.empty()) cfg += " -DCMAKE_TOOLCHAIN_FILE=" + Quote(tc);
  if (std::string tr = CENGINE_VCPKG_TRIPLET; !tr.empty()) cfg += " -DVCPKG_TARGET_TRIPLET=" + Quote(tr);
  // Without -G, Windows defaults to Visual Studio, which ignores CMAKE_CXX_COMPILER and uses MSVC
  if (!generator.empty()) cfg += " -G " + Quote(generator);
  if (std::string mk = CENGINE_MAKE_PROGRAM; !mk.empty()) cfg += " -DCMAKE_MAKE_PROGRAM=" + Quote(mk);
  if (std::string c = CENGINE_C_COMPILER; !c.empty()) cfg += " -DCMAKE_C_COMPILER=" + Quote(c);
  if (std::string cxx = CENGINE_CXX_COMPILER; !cxx.empty()) cfg += " -DCMAKE_CXX_COMPILER=" + Quote(cxx);
  {
    const fs::path deps = CENGINE_DEPS_DIR;
    const std::pair<const char*, const char*> shared[] = {{"TRACY", "tracy-src"}, {"INIPP", "inipp-src"}};
    std::error_code ec;
    for (const auto& [var, dir] : shared)
      if (fs::exists(deps / dir, ec))
        cfg += std::string(" -DFETCHCONTENT_SOURCE_DIR_") + var + "=" + Quote(Fwd(deps / dir));
  }
#ifdef DEBUG
  cfg += " -DDEBUG=true";
#endif
  if (!compiler_args.empty()) cfg += " -DCMAKE_CXX_FLAGS=" + Quote(compiler_args);
  if (!cmake_args.empty()) cfg += " " + cmake_args;
  SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Configuring: {}", cfg);
  if (Run(cfg, &out) != 0)
  {
    SPDLOG_LOGGER_ERROR(ENGINE_UTIL_LOGGER, "CMake configure failed");
    return false;
  }
  return true;
}

bool Project::Build(std::string* output)
{
  std::lock_guard lock(BuildMutex());
  std::string local;
  std::string& out = output ? *output : local;
  auto log = ENGINE_UTIL_LOGGER;

  if (!Configure(&out))
    return last_build.success = false;

  std::string bld = PkgEnvPrefix() + "cmake --build " + Quote(Fwd(BuildPath())) + " --parallel";
  SPDLOG_LOGGER_INFO(log, "Building: {}", bld);
  bool ok = Run(bld, &out) == 0;
  last_build.success = ok;
  last_build.build_time = std::chrono::duration_cast<std::chrono::seconds>(
    std::chrono::system_clock::now().time_since_epoch()).count();
  if (!ok)
    SPDLOG_LOGGER_ERROR(log, "Build failed");
  return ok;
}

bool Project::BuildScripts(std::string* output)
{
  std::lock_guard lock(BuildMutex());
  std::string local;
  std::string& out = output ? *output : local;

  std::error_code ec;
  const bool configured = fs::exists(BuildPath() / "CMakeCache.txt", ec) &&
    (fs::exists(BuildPath() / "build.ninja", ec) || fs::exists(BuildPath() / "Makefile", ec));
  if (!configured && !Configure(&out))
    return false;

  std::string bld = PkgEnvPrefix() + "cmake --build " + Quote(Fwd(BuildPath())) + " --target scripts --parallel";
  SPDLOG_LOGGER_INFO(ENGINE_UTIL_LOGGER, "Building scripts: {}", bld);
  return Run(bld, &out) == 0;
}
